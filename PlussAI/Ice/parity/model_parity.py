#!/usr/bin/env python
"""Ice's image models against torchvision.

The reference model is built with torchvision, given random weights (batch-norm statistics included, so that evaluation mode
does real work), and run in float64. Its weights are written to a .safetensors file under the names Ice uses, the Ice model
loads them (every parameter and buffer must be found, with the right shape) and runs the same input in evaluation mode. The
output, and the output of every stage the model exposes, must agree.

    python model_parity.py <path to ice_parity_runner> [--json results.json]

Needs torch and torchvision (the cpp_env environment has both).
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch
import torchvision

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
from to_safetensors import write as write_safetensors  # noqa: E402

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "NodeK" / "parity" / "modules"))
from framework import read_array, write_array  # noqa: E402  (the same tensor file format the runner reads)

TOLERANCE = 1e-9  # float64 on the CPU
GPU_TOLERANCE = 1e-3  # float32 on a GPU, against the float64 reference


def randomise(model, seed):
    g = torch.Generator().manual_seed(seed)
    with torch.no_grad():
        for p in model.parameters():
            p.add_(torch.randn(p.shape, generator=g, dtype=p.dtype) * 0.05)
        for name, b in model.named_buffers():
            if name.endswith("running_mean"):
                b.copy_(torch.randn(b.shape, generator=g, dtype=b.dtype) * 0.1)
            elif name.endswith("running_var"):
                b.copy_(torch.rand(b.shape, generator=g, dtype=b.dtype) + 0.5)


def vit_names(state, depth, width):
    out = {"class_token": state["class_token"], "positions": state["encoder.pos_embedding"],
           "patches.weight": state["conv_proj.weight"], "patches.bias": state["conv_proj.bias"],
           "encoder.norm_weight": state["encoder.ln.weight"], "encoder.norm_bias": state["encoder.ln.bias"],
           "head.weight": state["heads.head.weight"], "head.bias": state["heads.head.bias"]}
    for i in range(depth):
        t = f"encoder.layers.encoder_layer_{i}."
        n = f"encoder.layer{i}."
        w, b = state[t + "self_attention.in_proj_weight"], state[t + "self_attention.in_proj_bias"]
        for k, name in enumerate(("q", "k", "v")):
            out[f"{n}self_attn.{name}_weight"] = w[k * width:(k + 1) * width]
            out[f"{n}self_attn.{name}_bias"] = b[k * width:(k + 1) * width]
        out[n + "self_attn.out_weight"] = state[t + "self_attention.out_proj.weight"]
        out[n + "self_attn.out_bias"] = state[t + "self_attention.out_proj.bias"]
        for ours, theirs in (("norm1", "ln_1"), ("norm2", "ln_2")):
            out[f"{n}{ours}_weight"] = state[f"{t}{theirs}.weight"]
            out[f"{n}{ours}_bias"] = state[f"{t}{theirs}.bias"]
        for ours, theirs in (("linear1", "mlp.0"), ("linear2", "mlp.3")):
            out[f"{n}{ours}.weight"] = state[f"{t}{theirs}.weight"]
            out[f"{n}{ours}.bias"] = state[f"{t}{theirs}.bias"]
    return out


def resnet_features(model, x):
    h = model.maxpool(model.relu(model.bn1(model.conv1(x))))
    outs = []
    for layer in (model.layer1, model.layer2, model.layer3, model.layer4):
        h = layer(h)
        outs.append(h)
    return outs[1:]  # Ice's features() leaves out the first stage


class DoubleConv(torch.nn.Module):
    def __init__(self, i, o):
        super().__init__()
        self.conv1, self.bn1 = torch.nn.Conv2d(i, o, 3, padding=1, bias=False), torch.nn.BatchNorm2d(o)
        self.conv2, self.bn2 = torch.nn.Conv2d(o, o, 3, padding=1, bias=False), torch.nn.BatchNorm2d(o)

    def forward(self, x):
        return torch.relu(self.bn2(self.conv2(torch.relu(self.bn1(self.conv1(x))))))


class UNet(torch.nn.Module):
    """The U-Net of Ronneberger et al. as the open-source Pytorch-UNet writes it: double convolutions with batch norm, max-pool
    down, transposed convolution up, the skip connection concatenated before the skipped half, a 1x1 convolution at the end."""

    def __init__(self, channels, classes, width, depth):
        super().__init__()
        self.depth = depth
        i = channels
        for level in range(depth + 1):
            self.add_module(f"down{level}", DoubleConv(i, width << level))
            i = width << level
        for level in range(depth - 1, -1, -1):
            o = width << level
            self.add_module(f"widen{level}", torch.nn.ConvTranspose2d(2 * o, o, 2, stride=2))
            self.add_module(f"up{level}", DoubleConv(2 * o, o))
        self.last = torch.nn.Conv2d(width, classes, 1)

    def forward(self, x):
        seen = []
        for level in range(self.depth + 1):
            x = getattr(self, f"down{level}")(x if level == 0 else torch.nn.functional.max_pool2d(x, 2))
            seen.append(x)
        for level in range(self.depth - 1, -1, -1):
            x = getattr(self, f"up{level}")(torch.cat([seen[level], getattr(self, f"widen{level}")(x)], 1))
        return self.last(x)


def cases():
    out = []
    for depth in (18, 34, 50):
        for classes, channels, size in ((10, 3, 64), (7, 1, 48)):
            model = getattr(torchvision.models, f"resnet{depth}")(num_classes=classes)
            if channels != 3:
                model.conv1 = torch.nn.Conv2d(channels, 64, 7, 2, 3, bias=False)
            out.append((f"ResNet-{depth} classes={classes} channels={channels} input={size}x{size}", "ice.resnet",
                        {"depth": depth, "classes": classes, "channels": channels}, model, (2, channels, size, size)))
    for depth, width, heads, mlp, patch, image in ((2, 16, 2, 32, 8, 32), (3, 24, 4, 48, 4, 16), (1, 8, 1, 16, 16, 32)):
        model = torchvision.models.VisionTransformer(image_size=image, patch_size=patch, num_layers=depth, num_heads=heads,
                                                     hidden_dim=width, mlp_dim=mlp, num_classes=10)
        out.append((f"ViT layers={depth} width={width} heads={heads} patch={patch} image={image}", "ice.vit",
                    {"classes": 10, "image": image, "patch": patch, "channels": 3, "width": width, "depth": depth, "heads": heads, "mlp": mlp},
                    model, (2, 3, image, image)))
    for classes, channels, width, depth, size in ((2, 3, 8, 2, 32), (5, 1, 4, 3, 32), (3, 3, 6, 1, 24)):
        out.append((f"UNet classes={classes} channels={channels} width={width} depth={depth} input={size}x{size}", "ice.unet",
                    {"classes": classes, "channels": channels, "width": width, "depth": depth}, UNet(channels, classes, width, depth),
                    (2, channels, size, size)))
    return out


def relative(a, b):
    if a.shape != b.shape:
        return float("inf")
    return float(np.max(np.abs(a - b) / np.maximum(np.abs(b), 1.0)))


def relative_to_largest(a, b):
    """The largest difference as a share of the largest value: a float32 run of a deep network keeps its digits relative to the size of
    its activations, which random weights can make very large."""
    return float(np.max(np.abs(a - b)) / max(float(np.max(np.abs(b))), 1.0))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--device", default="cpu", choices=["cpu", "mps", "cuda"], help="run Ice on this device; the reference stays on the CPU")
    arguments = parser.parse_args()
    tolerance = TOLERANCE if arguments.device == "cpu" else GPU_TOLERANCE
    compare = relative if arguments.device == "cpu" else relative_to_largest
    results = []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        lines, refs = [], []
        for n, (name, kind, settings, model, shape) in enumerate(cases()):
            model = model.double().eval()
            randomise(model, 100 + n)
            x = torch.randn(shape, dtype=torch.float64, generator=torch.Generator().manual_seed(7 + n))
            state = {k: v.detach() for k, v in model.state_dict().items() if not k.endswith("num_batches_tracked")}
            if kind == "ice.vit":
                state = vit_names(state, settings["depth"], settings["width"])
            write_safetensors(state, folder / f"c{n}.safetensors")
            write_array(folder / f"c{n}.x.bin", x.numpy())
            with torch.no_grad():
                expected = [model(x).numpy()]
                if kind == "ice.resnet":
                    expected += [t.numpy() for t in resnet_features(model, x)]
                elif kind == "ice.vit":
                    tokens = torch.cat([model.class_token.expand(x.shape[0], -1, -1), model.conv_proj(x).flatten(2).transpose(1, 2)], 1)
                    expected += [model.encoder(tokens).numpy()]
            words = " ".join(f"{k}={v}" for k, v in settings.items())
            lines.append(f"{kind} {words} in={folder}/c{n}.x.bin w={folder}/c{n}.safetensors out={folder}/c{n}")
            refs.append((name, kind, expected))
        listing = folder / "cases.txt"
        listing.write_text("\n".join(lines) + "\n")
        listing.write_text("\n".join(l + f" device={arguments.device}" for l in listing.read_text().splitlines()) + "\n")
        subprocess.run([arguments.runner, str(listing)], check=True)
        for n, (name, kind, expected) in enumerate(refs):
            err = folder / f"c{n}.err"
            row = {"model": name, "ok": False, "output": None, "stages": None, "note": ""}
            if err.exists():
                row["note"] = err.read_text()[:200]
            else:
                ran_on = (folder / f"c{n}.device").read_text().strip() if (folder / f"c{n}.device").exists() else "?"
                row["output"] = compare(read_array(folder / f"c{n}.y.bin"), expected[0])
                stages = []
                for i, e in enumerate(expected[1:]):
                    f = folder / f"c{n}.f{i}.bin"
                    if e is not None and f.exists():
                        stages.append(compare(read_array(f), e))
                row["stages"] = max(stages) if stages else None
                row["ok"] = ran_on == arguments.device and row["output"] <= tolerance and (row["stages"] is None or row["stages"] <= tolerance)
                if ran_on != arguments.device:
                    row["note"] = f"ran on {ran_on}"
            results.append(row)
    for r in results:
        print(("ok   " if r["ok"] else "FAIL ") + r["model"], r["output"], r["stages"], r["note"])
    if arguments.json:
        Path(arguments.json).write_text(json.dumps(results, indent=1))
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

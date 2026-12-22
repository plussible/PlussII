#!/usr/bin/env python
"""Speed of NodeK modules, losses and optimizers against torch and TensorFlow.

Each item is one call that builds the layer, loads the given weights, runs the forward pass and (for the layers and losses)
the backward pass, or (for the optimizers) applies 12 update steps. All three libraries do the same work from the same files and
the same values, in float32 on the CPU with their default number of threads. The number reported is the median over the
repetitions, in milliseconds. The timings are of this machine on the day they were taken; nothing here is a claim about another one.

    python module_bench.py <path to nodek_module_parity_runner> [--json results.json] [--reps 15]
"""

import argparse
import json
import statistics
import subprocess
import tempfile
import time
from pathlib import Path

import numpy as np
import torch
import torch.nn.functional as F
import tensorflow as tf

import cases_attention as ca
import cases_optim as co
import cases_rnn as cr
import framework as fw
from framework import Case, NP_DTYPES

DTYPE = "float32"
NPD = NP_DTYPES[DTYPE]


def rn(seed, *shape, scale=1.0):
    return (np.random.default_rng(seed).standard_normal(shape) * scale).astype(NPD)


def items():
    out = []
    # linear
    n, i, o = 512, 1024, 1024
    out.append(("linear 512 x 1024 -> 1024", Case("bench", "linear", "layer.fusion", {"width": o}, [rn(1, n, i)], {"weight": rn(2, o, i, scale=0.03), "bias": rn(3, o)},
                torch=lambda a, weight, bias: F.linear(a, weight, bias), tf=lambda a, weight, bias: tf.matmul(a, tf.transpose(weight)) + bias, dtype=DTYPE)))
    # conv
    x = rn(4, 8, 16, 64, 64)
    w = rn(5, 32, 16, 3, 3, scale=0.1)
    out.append(("conv2d 3x3, 16 -> 32 channels, 8 x 64 x 64", Case("bench", "conv", "conv.2d", {"cout": 32, "k": 3, "padding": 1, "nobias": 1}, [x], {"weight": w},
                torch=lambda a, weight: F.conv2d(a, weight, padding=1),
                tf=lambda a, weight: tf.transpose(tf.nn.conv2d(tf.transpose(a, (0, 2, 3, 1)), tf.transpose(weight, (2, 3, 1, 0)), 1, "SAME"), (0, 3, 1, 2)), dtype=DTYPE)))
    # layer norm
    x = rn(6, 64, 128, 512)
    out.append(("layer_norm 64 x 128 x 512", Case("bench", "ln", "norm.layer", {}, [x], {"weight": rn(7, 512), "bias": rn(8, 512)},
                torch=lambda a, weight, bias: F.layer_norm(a, (512,), weight, bias, 1e-5),
                tf=lambda a, weight, bias: (lambda m, v: (a - m) / tf.sqrt(v + 1e-5) * weight + bias)(*tf.nn.moments(a, [-1], keepdims=True)), dtype=DTYPE)))
    # gelu
    x = rn(9, 256, 4096)
    out.append(("gelu 256 x 4096", Case("bench", "gelu", "act.gelu", {"tanh": 0}, [x], {}, torch=lambda a: F.gelu(a), tf=lambda a: tf.nn.gelu(a, approximate=False), dtype=DTYPE)))
    # cross entropy
    scores = rn(10, 4096, 1000)
    classes = np.random.default_rng(11).integers(0, 1000, 4096).astype(np.int64)
    out.append(("cross_entropy 4096 x 1000", Case("bench", "ce", "loss.cross_entropy", {"red": "mean", "class_dim": 1}, [scores, classes], {},
                torch=lambda s, c: F.cross_entropy(s, c), tf=lambda s, c: tf.reduce_mean(tf.nn.sparse_softmax_cross_entropy_with_logits(c, s)), dtype=DTYPE, constants=(1,))))
    # lstm
    steps, batch, inp, hid = 50, 32, 64, 128
    params = cr.weights("lstm", inp, hid, 1, False, 0, DTYPE, 21)
    out.append(("LSTM 50 steps, batch 32, 64 -> 128", Case("bench", "lstm", "rnn.lstm", {"hidden": hid, "layers": 1}, [rn(22, steps, batch, inp)], params,
                torch=cr.torch_run("lstm", hid, 1, False, False, 0, "tanh", False), tf=cr.tf_run("lstm", hid, 1, False, False, "tanh", False),
                tf_params_not_differentiated=True, dtype=DTYPE)))
    # attention and transformer layer
    ca.E, ca.H, ca.FF = 256, 8, 1024
    seq, b = 64, 16
    q = rn(23, seq, b, 256)
    out.append(("multi-head attention 64 x 16 x 256, 8 heads", Case("bench", "mha", "attn.mha", {"embed": 256, "heads": 8}, [q, q, q], ca.attention_params("", DTYPE, 24),
                torch=ca.run_torch_mha(False, True, True, False, False, False), tf=ca.tf_mha(False, True, False, False, False, DTYPE), tf_params_not_differentiated=True, dtype=DTYPE)))
    out.append(("transformer encoder layer 64 x 16 x 256, 8 heads, ff 1024",
                Case("bench", "enc", "attn.encoder_layer", {"d_model": 256, "heads": 8, "ff": 1024}, [q], ca.block_params("encoder", DTYPE, 25),
                     torch=ca.run_torch_layer("encoder", "relu", False, True, False, False), tf=ca.run_tf_layer("encoder", "relu", False, False, False, DTYPE),
                     tf_params_not_differentiated=True, dtype=DTYPE)))
    # optimizers, 12 steps over 2 parameters of 1,000,000 values
    n0, steps = 1_000_000, 12
    p0, p1 = rn(31, n0), rn(32, 1000, 1000)
    g0, g1 = rn(33, steps, n0), rn(34, steps, 1000, 1000)
    O, K = torch.optim, tf.keras.optimizers
    for name, kind, settings, mk_t, mk_k in (
            ("SGD momentum 0.9, 12 steps over 2 x 1M values", "opt.sgd", {"lr": 0.1, "momentum": 0.9}, lambda p: O.SGD(p, lr=0.1, momentum=0.9), lambda: K.SGD(0.1, momentum=0.9)),
            ("Adam, 12 steps over 2 x 1M values", "opt.adam", {"lr": 0.01}, lambda p: O.Adam(p, lr=0.01), lambda: K.Adam(0.01)),
            ("AdamW, 12 steps over 2 x 1M values", "opt.adamw", {"lr": 0.01}, lambda p: O.AdamW(p, lr=0.01, weight_decay=0.01), lambda: K.AdamW(0.01, weight_decay=0.01)),
            ("RMSprop, 12 steps over 2 x 1M values", "opt.rmsprop", {"lr": 0.01}, lambda p: O.RMSprop(p, lr=0.01), lambda: K.RMSprop(0.01))):
        out.append((name, Case("bench", name, kind, settings, [p0, p1, g0, g1], {}, torch=co.torch_trajectory(mk_t), tf=co.tf_trajectory(mk_k), dtype=DTYPE, backward=False)))
    return out


def shrink(a):
    """The same tensor cut to one row (and to 4 x 4 for images): what is left of a call is building the layer and loading weights."""
    if a.ndim == 4:
        return a[:1, :, :4, :4]
    if a.ndim == 3:
        return a[:1, :1]
    if a.ndim == 2 and a.dtype.kind == "f":
        return a[:1]
    return a


def clock(fn, reps):
    fn()
    fn()
    t = []
    for _ in range(reps):
        s = time.perf_counter()
        fn()
        t.append(time.perf_counter() - s)
    return statistics.median(t) * 1000.0


def torch_forward_ms(case, reps):
    xs = [torch.from_numpy(a) for a in case.inputs]
    ps = {k: torch.from_numpy(v) for k, v in case.params.items()}
    with torch.no_grad():
        return clock(lambda: case.torch(*xs, **ps), reps)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--reps", type=int, default=15)
    a = parser.parse_args()
    results = []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        lines, rows = [], []
        for n, (name, case) in enumerate(items()):
            words = [case.kind] + [f"{k}={v}" for k, v in case.settings.items()]
            files = []
            for j, arr in enumerate(case.inputs):
                p = folder / f"c{n}_in{j}.bin"
                fw.write_array(p, arr)
                files.append(str(p))
            words.append("in=" + ",".join(files))
            for k, v in case.params.items():
                p = folder / f"c{n}_p_{k}.bin"
                fw.write_array(p, v)
                words.append(f"p.{k}={p}")
            sens = None
            if case.backward:
                probe = (case.torch(*[torch.from_numpy(x) for x in case.inputs], **{k: torch.from_numpy(v) for k, v in case.params.items()}))
                probe = probe[0] if isinstance(probe, (tuple, list)) else probe
                sens = np.random.default_rng(5).standard_normal(tuple(probe.shape)).astype(NPD)
                p = folder / f"c{n}_sens.bin"
                fw.write_array(p, sens)
                words.append(f"sens={p}")
            words.append(f"bench={a.reps}")
            words.append(f"out={folder}/c{n}")
            lines.append(" ".join(words))
            # the same call on cut-down inputs and no backward pass: what is left is building the layer and loading its weights
            if not case.kind.startswith("opt."):
                small = [w for w in words if not w.startswith(("in=", "sens=", "out="))]
                small_in = []
                for j, arr in enumerate(case.inputs):
                    p = folder / f"c{n}_small{j}.bin"
                    fw.write_array(p, shrink(arr))
                    small_in.append(str(p))
                small += ["in=" + ",".join(small_in), f"out={folder}/s{n}"]
                lines.append(" ".join(small))
            rows.append((name, case, sens))
        (folder / "cases.txt").write_text("\n".join(lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
        for n, (name, case, sens) in enumerate(rows):
            t = folder / f"c{n}.time"
            nodek = float(t.read_text()) * 1000.0 if t.exists() else None
            st = folder / f"s{n}.time"
            built = float(st.read_text()) * 1000.0 if st.exists() else 0.0
            nodek_total = nodek
            nodek = None if nodek is None else max(nodek - built, 0.0)
            torch_ms = clock(lambda: fw.reference_torch(case, sens), a.reps)
            tf_ms = clock(lambda: fw.reference_tf(case, sens), a.reps) if case.tf else None
            fwd = float((folder / f"c{n}.forward").read_text()) * 1000.0 if (folder / f"c{n}.forward").exists() else None
            tfwd = torch_forward_ms(case, a.reps)
            results.append({"item": name, "nodek_forward_ms": fwd, "torch_forward_ms": tfwd, "nodek_ms": nodek, "nodek_total_ms": nodek_total, "nodek_build_ms": built, "torch_ms": torch_ms, "tf_ms": tf_ms})
            print(f"{name:62s} build {built:.2f} NodeK {nodek if nodek is None else round(nodek, 3)}  torch {torch_ms:.3f}  TF {tf_ms if tf_ms is None else round(tf_ms, 3)}", flush=True)
    if a.json:
        Path(a.json).write_text(json.dumps({"threads": {"torch": torch.get_num_threads()}, "results": results}, indent=1))


if __name__ == "__main__":
    main()

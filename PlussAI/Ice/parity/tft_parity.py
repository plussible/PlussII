#!/usr/bin/env python
"""The building blocks of Ice's temporal fusion transformer against pytorch-forecasting's.

Compared in float64, in evaluation mode, with random weights copied by name into the Ice block:

* the gated residual network (with and without a static context), for input width = output width;
* the gated add-and-norm block (a gated linear unit, a residual add and a layer norm);
* the quantile loss.

The variable-selection block and the attention differ by design and are not compared here; see the report.

    PYTHONPATH=<folder with pytorch-forecasting and lightning> python tft_parity.py <path to ice_parity_runner> [--json out.json]
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent / "NodeK" / "parity" / "modules"))
from to_safetensors import write as write_safetensors  # noqa: E402
from framework import read_array, write_array  # noqa: E402
from pytorch_forecasting.models.temporal_fusion_transformer.sub_modules import GateAddNorm, GatedResidualNetwork  # noqa: E402
from pytorch_forecasting.metrics import QuantileLoss  # noqa: E402

TOLERANCE = 1e-10


def randomise(model, seed):
    g = torch.Generator().manual_seed(seed)
    with torch.no_grad():
        for p in model.parameters():
            p.copy_(torch.randn(p.shape, generator=g, dtype=p.dtype) * 0.5)


def glu_names(state, prefix, name):
    """pytorch-forecasting's gated linear unit is one linear layer of twice the width: the first half is the value, the second the gate."""
    w, b = state[f"{prefix}fc.weight"], state[f"{prefix}fc.bias"]
    h = w.shape[0] // 2
    return {f"{name}.weight": w[:h], f"{name.replace('value', 'gate')}.weight": w[h:],
            f"{name}.bias": b[:h], f"{name.replace('value', 'gate')}.bias": b[h:]}


def grn_state(model, context):
    s = {k: v.detach() for k, v in model.state_dict().items()}
    out = {"fc1.weight": s["fc1.weight"], "fc1.bias": s["fc1.bias"], "fc2.weight": s["fc2.weight"], "fc2.bias": s["fc2.bias"],
           "norm.weight": s["gate_norm.add_norm.norm.weight"], "norm.bias": s["gate_norm.add_norm.norm.bias"]}
    out.update(glu_names(s, "gate_norm.glu.", "value"))
    if context:
        out["fc_context.weight"] = s["context.weight"]
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    a = parser.parse_args()
    results, lines, refs = [], [], []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        n = 0
        for size, hidden, context, rows in ((4, 8, 0, 6), (6, 6, 0, 3), (5, 12, 3, 7), (8, 4, 8, 2)):
            torch.manual_seed(n)
            m = GatedResidualNetwork(size, hidden, size, dropout=0.0, context_size=context or None).double().eval()
            randomise(m, 10 + n)
            x = torch.randn(rows, 3, size, dtype=torch.float64)
            c = torch.randn(rows, 3, context, dtype=torch.float64) if context else None
            write_safetensors(grn_state(m, bool(context)), folder / f"c{n}.safetensors")
            write_array(folder / f"c{n}.x.bin", x.numpy())
            words = f"input={size} hidden={hidden} output={size} context={context}"
            if context:
                write_array(folder / f"c{n}.ctx.bin", c.numpy())
                words += f" ctx={folder}/c{n}.ctx.bin"
            lines.append(f"ice.tft_grn {words} in={folder}/c{n}.x.bin w={folder}/c{n}.safetensors out={folder}/c{n}")
            with torch.no_grad():
                refs.append((f"gated residual network width={size} hidden={hidden} context={context}", m(x, c).numpy()))
            n += 1
        for size, rows in ((4, 5), (16, 2)):
            m = GateAddNorm(size, size, size, trainable_add=False, dropout=None).double().eval()
            randomise(m, 20 + n)
            x, skip = torch.randn(rows, 3, size, dtype=torch.float64), torch.randn(rows, 3, size, dtype=torch.float64)
            s = {k: v.detach() for k, v in m.state_dict().items()}
            state = {"norm.weight": s["add_norm.norm.weight"], "norm.bias": s["add_norm.norm.bias"]}
            state.update(glu_names(s, "glu.", "value"))
            write_safetensors(state, folder / f"c{n}.safetensors")
            write_array(folder / f"c{n}.x.bin", x.numpy())
            write_array(folder / f"c{n}.skip.bin", skip.numpy())
            lines.append(f"ice.tft_gate size={size} skip={folder}/c{n}.skip.bin in={folder}/c{n}.x.bin w={folder}/c{n}.safetensors out={folder}/c{n}")
            with torch.no_grad():
                refs.append((f"gated add-and-norm width={size}", m(x, skip).numpy()))
            n += 1
        for qs, rows, horizon in (((0.1, 0.5, 0.9), 5, 4), ((0.02, 0.25, 0.5, 0.75, 0.98), 3, 6), ((0.5,), 8, 2)):
            pred = torch.randn(rows, horizon, len(qs), dtype=torch.float64)
            target = torch.randn(rows, horizon, dtype=torch.float64)
            write_array(folder / f"c{n}.x.bin", pred.numpy())
            write_array(folder / f"c{n}.target.bin", target.numpy())
            lines.append(f"ice.tft_quantile q={','.join(map(str, qs))} target={folder}/c{n}.target.bin in={folder}/c{n}.x.bin out={folder}/c{n}")
            loss = QuantileLoss(quantiles=list(qs)).loss(pred, target)
            # pytorch-forecasting writes the pinball loss with a factor of two in front (its QuantileLoss.loss); Ice's is the
            # pinball loss itself, so the reference is halved here and the row says so.
            refs.append((f"quantile loss quantiles={list(qs)} (pytorch-forecasting's is twice the pinball loss)", np.asarray(loss.mean().item() / 2.0)))
            n += 1
        (folder / "cases.txt").write_text("\n".join(lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
        for i, (name, expected) in enumerate(refs):
            err = folder / f"c{i}.err"
            row = {"model": name, "ok": False, "output": None, "stages": None, "note": ""}
            if err.exists():
                row["note"] = err.read_text()[:200]
            else:
                got = read_array(folder / f"c{i}.y.bin")
                row["output"] = float(np.max(np.abs(got.reshape(expected.shape) - expected) / np.maximum(np.abs(expected), 1.0)))
                row["ok"] = row["output"] <= TOLERANCE
            results.append(row)
    for r in results:
        print(("ok   " if r["ok"] else "FAIL ") + r["model"], r["output"], r["note"])
    if a.json:
        Path(a.json).write_text(json.dumps(results, indent=1))
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

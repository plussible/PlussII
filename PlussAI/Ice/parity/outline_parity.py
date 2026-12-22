#!/usr/bin/env python
"""Ice's DataFrame standardization, early stopping and save/load against a hand-written torch loop.

Every case trains `Outline(Fusion(f, w), ReLU, Fusion(w, 1))` with mean squared error and Adam, batches in file order. The starting
weights come from a run of one epoch at a learning rate of 1e-9; torch then trains from the same weights.

  * frame cases: a DataFrame trained with `standardize = true`. The oracle standardizes with the column means and the population standard
    deviation of the training rows. Compared: the saved mean and standard deviation, the trained weights, and the prediction on new rows
    (the same standardization must be applied to them).
  * split cases: separate training and validation sets, early stopping on the validation loss with a patience, a minimum improvement
    and, in some cases, the best weights restored. Compared: the number of epochs run, the validation loss of every epoch and the weights.
  * every case: a freshly built model that loads the saved file must predict exactly what the trained model predicted.

    python outline_parity.py <path to ice_parity_runner> [--json out.json]
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "NodeK" / "parity" / "modules"))
from framework import read_array, write_array  # noqa: E402

TOLERANCE = 5e-5  # float32 training on the CPU
GPU_TOLERANCE = 5e-4  # float32 training on a GPU, whose sums add in another order


def read_weights(path):
    body = [l for l in Path(path).read_text().splitlines() if l.startswith("param_") and not l.startswith("param_count")]
    out = []
    for k in range(0, len(body), 2):
        shape = [int(float(x)) for x in body[k].partition("=")[2].split()]
        out.append(np.array([float(x) for x in body[k + 1].partition("=")[2].split()]).reshape(shape))
    return out


def net(f, w, weights):
    m = torch.nn.Sequential(torch.nn.Linear(f, w), torch.nn.ReLU(), torch.nn.Linear(w, 1))
    with torch.no_grad():
        for p, v in zip((m[0].weight, m[0].bias, m[2].weight, m[2].bias), weights):
            p.copy_(torch.from_numpy(v))
    return m


def flat(m):
    return [p.detach().numpy() for p in (m[0].weight, m[0].bias, m[2].weight, m[2].bias)]


def gap(got, want):
    return max(float(np.max(np.abs(np.asarray(g) - np.asarray(r)))) for g, r in zip(got, want))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--device", default="cpu", choices=["cpu", "mps", "cuda"], help="train Ice on this device; the reference stays on the CPU")
    parser.add_argument("--keep", help="a folder to leave the files in")
    a = parser.parse_args()
    rng = np.random.default_rng(1)
    cases = []
    with tempfile.TemporaryDirectory() as _scratch:
        folder = Path(a.keep) if a.keep else Path(_scratch)
        folder.mkdir(exist_ok=True)
        lines = []
        # frame: features, width, rows, epochs, batch, lr, scale of the columns
        for n, (f, w, rows, epochs, batch, lr, scale) in enumerate([(3, 6, 20, 4, 6, 0.01, 1.0), (4, 5, 30, 3, 8, 0.02, 100.0), (2, 8, 17, 5, 5, 0.01, 0.01)]):
            x = (rng.standard_normal((rows, f)) * scale + 3 * scale).astype(np.float32)
            y = rng.standard_normal(rows).astype(np.float32)
            xt = (rng.standard_normal((9, f)) * scale + 3 * scale).astype(np.float32)
            for j in range(f):
                write_array(folder / f"fx{n}_{j}", x[:, j].copy())
                write_array(folder / f"fxt{n}_{j}", xt[:, j].copy())
            write_array(folder / f"fy{n}", y)
            write_array(folder / f"fxt{n}", xt)
            base = f"ice.outline mode=frame features={f} width={w} seed={n + 1} x={folder}/fx{n}_ y={folder}/fy{n} xt={folder}/fxt{n}_"
            lines.append(f"{base} batch={rows} epochs=1 lr=1e-9 out={folder}/finit{n}")
            lines.append(f"{base} batch={batch} epochs={epochs} lr={lr} out={folder}/ftrain{n}")
            cases.append(("frame", f"DataFrame standardization, {rows} rows x {f} columns of scale {scale:g}, {epochs} epochs of batch {batch}",
                          dict(n=n, f=f, w=w, epochs=epochs, batch=batch, lr=lr, x=x, y=y, xt=xt)))
        # split: features, width, train rows, val rows, epochs, patience, min_delta, restore, lr
        for n, (f, w, tr, va, epochs, patience, min_delta, restore, lr) in enumerate([
                (3, 24, 12, 40, 60, 3, 1e-6, 0, 0.05), (3, 24, 12, 40, 60, 3, 1e-6, 1, 0.05),
                (4, 16, 14, 30, 60, 5, 1e-2, 1, 0.03), (2, 12, 10, 25, 40, 2, 0.0, 0, 0.1)]):
            x = rng.standard_normal((tr, f)).astype(np.float32)
            y = rng.standard_normal((tr, 1)).astype(np.float32)
            xv = rng.standard_normal((va, f)).astype(np.float32)
            yv = rng.standard_normal((va, 1)).astype(np.float32)
            xt = rng.standard_normal((9, f)).astype(np.float32)
            for k, v in dict(x=x, y=y, xv=xv, yv=yv, xt=xt).items():
                write_array(folder / f"s{k}{n}.bin", v)
            base = (f"ice.outline mode=split features={f} width={w} seed={n + 11} x={folder}/sx{n}.bin y={folder}/sy{n}.bin xv={folder}/sxv{n}.bin "
                    f"yv={folder}/syv{n}.bin xt={folder}/sxt{n}.bin")
            lines.append(f"{base} batch={tr} epochs=1 lr=1e-9 patience=99 min_delta=0 restore=0 out={folder}/sinit{n}")
            lines.append(f"{base} batch=4 epochs={epochs} lr={lr} patience={patience} min_delta={min_delta} restore={restore} out={folder}/strain{n}")
            cases.append(("split", f"early stopping, patience {patience}, min delta {min_delta:g}, {'best weights restored' if restore else 'last weights kept'}, "
                          f"{tr} training and {va} validation rows",
                          dict(n=n, f=f, w=w, epochs=epochs, batch=4, lr=lr, x=x, y=y, xv=xv, yv=yv, xt=xt, patience=patience, min_delta=min_delta, restore=restore)))
        (folder / "cases.txt").write_text("\n".join(lines) + "\n")
        import os
        (folder / "cases.txt").write_text("\n".join(l + f" device={a.device}" for l in lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)

        results = []
        for kind, name, c in cases:
            n = c["n"]
            row = {"model": name, "ok": False, "output": None, "stages": None, "note": ""}
            try:
                tag = "f" if kind == "frame" else "s"
                tol = TOLERANCE if a.device == "cpu" else GPU_TOLERANCE
                ran_on = (folder / f"{tag}train{n}.device").read_text().strip()
                m = net(c["f"], c["w"], read_weights(f"{folder}/{tag}init{n}.model"))
                opt = torch.optim.Adam(m.parameters(), lr=c["lr"])
                x, y, xt = (torch.from_numpy(c[k]) for k in ("x", "y", "xt"))
                if kind == "frame":
                    mean = x.double().mean(0)
                    std = ((x.double() - mean) ** 2).mean(0).clamp_min(1e-12).sqrt()
                    stats = np.array([float(v) for v in (folder / f"ftrain{n}.model.standardize").read_text().splitlines()[2].split()])
                    stats_std = np.array([float(v) for v in (folder / f"ftrain{n}.model.standardize").read_text().splitlines()[3].split()])
                    d_stats = max(float(np.max(np.abs(stats - mean.numpy()) / np.abs(mean.numpy()).clip(1e-12))) if False else float(np.max(np.abs(stats - mean.numpy()) / np.maximum(np.abs(mean.numpy()), std.numpy()))),
                                  float(np.max(np.abs(stats_std - std.numpy()) / std.numpy())))
                    z = ((x.double() - mean) / std).float()
                    zt = ((xt.double() - mean) / std).float()
                    for _ in range(c["epochs"]):
                        for i in range(0, z.shape[0], c["batch"]):
                            loss = torch.nn.functional.mse_loss(m(z[i:i + c["batch"]]).reshape(-1), y[i:i + c["batch"]])
                            opt.zero_grad(); loss.backward(); opt.step()
                    got = read_weights(f"{folder}/ftrain{n}.model")
                    with torch.no_grad():
                        want = m(zt).numpy()
                    d_pred = float(np.max(np.abs(read_array(folder / f"ftrain{n}.pred.bin").reshape(want.shape) - want)))
                    d_w = gap(got, flat(m))
                    d_load = float(np.max(np.abs(read_array(folder / f"ftrain{n}.pred.bin") - read_array(folder / f"ftrain{n}.loaded.bin"))))
                    row["output"], row["stages"] = max(d_w, d_pred), max(d_stats, d_load)
                    row["ok"] = max(d_w, d_pred, d_stats) <= tol and d_load <= (0.0 if a.device == "cpu" else 1e-6) and ran_on == a.device
                    row["note"] = f"weights {d_w:.1e}, prediction {d_pred:.1e}, saved statistics {d_stats:.1e}, reloaded {d_load:.1e}"
                else:
                    xv, yv = torch.from_numpy(c["xv"]), torch.from_numpy(c["yv"])
                    best, best_w, wait, vals = None, None, 0, []
                    for _ in range(c["epochs"]):
                        for i in range(0, x.shape[0], c["batch"]):
                            loss = torch.nn.functional.mse_loss(m(x[i:i + c["batch"]]), y[i:i + c["batch"]])
                            opt.zero_grad(); loss.backward(); opt.step()
                        with torch.no_grad():
                            v = float(torch.nn.functional.mse_loss(m(xv), yv))
                        vals.append(v)
                        if best is None or v < best - c["min_delta"]:
                            best, wait = v, 0
                            best_w = [p.detach().clone() for p in m.parameters()]
                        else:
                            wait += 1
                            if wait >= c["patience"]:
                                break
                    if c["restore"]:
                        with torch.no_grad():
                            for p, b in zip(m.parameters(), best_w):
                                p.copy_(b)
                    got = read_weights(f"{folder}/strain{n}.model")
                    epochs_run = int((folder / f"strain{n}.epochs").read_text())
                    got_vals = [float(v) for v in (folder / f"strain{n}.val").read_text().split()]
                    d_val = max(abs(g - r) for g, r in zip(got_vals, vals)) if len(got_vals) == len(vals) else float("inf")
                    with torch.no_grad():
                        want = m(xt).numpy()
                    d_pred = float(np.max(np.abs(read_array(folder / f"strain{n}.pred.bin") - want)))
                    d_w = gap(got, flat(m))
                    d_load = float(np.max(np.abs(read_array(folder / f"strain{n}.pred.bin") - read_array(folder / f"strain{n}.loaded.bin"))))
                    row["output"], row["stages"] = max(d_w, d_pred), max(d_val, d_load)
                    row["ok"] = epochs_run == len(vals) and max(d_w, d_pred, d_val) <= tol and d_load <= (0.0 if a.device == "cpu" else 1e-6) and ran_on == a.device and epochs_run < c["epochs"]
                    row["note"] = (f"epochs run {epochs_run} (reference {len(vals)}, limit {c['epochs']}), weights {d_w:.1e}, "
                                   f"validation losses {d_val:.1e}, reloaded {d_load:.1e}")
            except Exception as e:  # noqa: BLE001
                row["note"] = f"{type(e).__name__}: {e}"[:300]
            results.append(row)
    for r in results:
        print(("ok   " if r["ok"] else "FAIL ") + r["model"], "|", r["note"])
    if a.json:
        Path(a.json).write_text(json.dumps(results, indent=1))
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

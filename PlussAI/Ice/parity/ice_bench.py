#!/usr/bin/env python
"""Speed of training through Ice against a hand-written torch loop and Keras' fit.

One call trains a three-layer network (features -> width -> width -> 1, ReLU) with Adam and mean squared error on random data,
in float32 on the CPU, batches in file order, no validation, no clipping. The number reported is the median over repetitions of
one whole training call, in seconds, with every library at its default number of threads. Timings are of this machine on the day
they were taken.

    python ice_bench.py <path to ice_parity_runner> [--json results.json]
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
import tensorflow as tf

tf.config.set_visible_devices([], "GPU")  # a CPU comparison


def torch_fit(x, y, width, batch, epochs):
    model = torch.nn.Sequential(torch.nn.Linear(x.shape[1], width), torch.nn.ReLU(), torch.nn.Linear(width, width), torch.nn.ReLU(), torch.nn.Linear(width, 1))
    opt = torch.optim.Adam(model.parameters(), lr=1e-3)
    for _ in range(epochs):
        for i in range(0, x.shape[0], batch):
            opt.zero_grad()
            torch.nn.functional.mse_loss(model(x[i:i + batch]), y[i:i + batch]).backward()
            opt.step()


def keras_fit(x, y, width, batch, epochs):
    model = tf.keras.Sequential([tf.keras.Input((x.shape[1],)), tf.keras.layers.Dense(width, activation="relu"), tf.keras.layers.Dense(width, activation="relu"), tf.keras.layers.Dense(1)])
    model.compile(optimizer=tf.keras.optimizers.Adam(1e-3), loss="mse")
    model.fit(x, y, batch_size=batch, epochs=epochs, shuffle=False, verbose=0)


def clock(fn, reps):
    fn()
    t = []
    for _ in range(reps):
        s = time.perf_counter()
        fn()
        t.append(time.perf_counter() - s)
    return statistics.median(t)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--reps", type=int, default=5)
    a = parser.parse_args()
    rows = []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        configs = [(20000, 32, 128, 256, 5), (20000, 32, 128, 32, 3), (50000, 64, 256, 512, 3)]
        lines = [f"ice.bench_mlp rows={r} features={f} width={w} batch={b} epochs={e} reps={a.reps} out={folder}/c{n}" for n, (r, f, w, b, e) in enumerate(configs)]
        (folder / "cases.txt").write_text("\n".join(lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
        for n, (r, f, w, b, e) in enumerate(configs):
            rng = np.random.default_rng(1)
            x, y = rng.standard_normal((r, f)).astype(np.float32), rng.standard_normal((r, 1)).astype(np.float32)
            xt, yt = torch.from_numpy(x), torch.from_numpy(y)
            row = {"rows": r, "features": f, "width": w, "batch": b, "epochs": e, "ice_s": float((folder / f"c{n}.time").read_text()),
                   "torch_s": clock(lambda: torch_fit(xt, yt, w, b, e), a.reps), "keras_s": clock(lambda: keras_fit(x, y, w, b, e), a.reps)}
            rows.append(row)
            print(row, flush=True)
    if a.json:
        Path(a.json).write_text(json.dumps(rows, indent=1))


if __name__ == "__main__":
    main()

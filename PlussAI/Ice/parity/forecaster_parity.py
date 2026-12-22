#!/usr/bin/env python
"""Ice's AutoregressiveForecaster against a hand-written recurrent forecaster in torch.

The forecaster reads the encoder window one step at a time (each step is the step's features and the previous target), then the
decoder window in the same way, feeding the true previous target while training and its own mean while forecasting. A linear
adapter maps the decoder's step to the width the LSTM takes, and a linear head gives a mean and a scale (softplus plus 1e-4);
the loss is the Gaussian negative log-likelihood and the optimizer is Adam.

The starting weights are read from a model trained for one update at a learning rate of 1e-9; the same windows are then trained
for K epochs by the forecaster and by torch from those weights. The trained weights are compared, and so are the free-running
forecasts (mean and scale) of the trained model.

    python forecaster_parity.py <path to ice_parity_runner> [--json out.json]
"""

import argparse
import json
import math
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch

sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent / "NodeK" / "parity" / "modules"))
from framework import read_array, write_array  # noqa: E402

TOLERANCE = 5e-5  # float32 training on the CPU
GPU_TOLERANCE = 5e-4  # float32 training on a GPU


def read_weights(path):
    body = [l for l in Path(path).read_text().splitlines() if l.startswith("param_") and not l.startswith("param_count")]
    out = []
    for k in range(0, len(body), 2):
        shape = [int(float(x)) for x in body[k].partition("=")[2].split()]
        out.append(np.array([float(x) for x in body[k + 1].partition("=")[2].split()]).reshape(shape))
    return out


class Forecaster(torch.nn.Module):
    def __init__(self, enc, dec, hidden, layers):
        super().__init__()
        self.rnn = torch.nn.LSTM(enc + 1, hidden, layers, batch_first=True)
        self.adapter = torch.nn.Linear(dec + 1, enc + 1)
        self.head = torch.nn.Linear(hidden, 2)

    def load(self, weights, layers):
        # order in the file: for each layer weight_ih, weight_hh and the bias(es); then the adapter and the head
        i = 0
        with torch.no_grad():
            for layer in range(layers):
                getattr(self.rnn, f"weight_ih_l{layer}").copy_(torch.from_numpy(weights[i]))
                getattr(self.rnn, f"weight_hh_l{layer}").copy_(torch.from_numpy(weights[i + 1]))
                i += 2
                rest = weights[i]
                getattr(self.rnn, f"bias_ih_l{layer}").copy_(torch.from_numpy(rest))
                getattr(self.rnn, f"bias_hh_l{layer}").zero_()
                getattr(self.rnn, f"bias_hh_l{layer}").requires_grad_(False)  # NodeK keeps one bias per layer
                i += 1
            for m in (self.adapter, self.head):
                m.weight.copy_(torch.from_numpy(weights[i]))
                m.bias.copy_(torch.from_numpy(weights[i + 1]))
                i += 2
        assert i == len(weights), (i, len(weights))

    def flat(self, layers):
        out = []
        for layer in range(layers):
            out += [getattr(self.rnn, f"weight_ih_l{layer}"), getattr(self.rnn, f"weight_hh_l{layer}"), getattr(self.rnn, f"bias_ih_l{layer}")]
        for m in (self.adapter, self.head):
            out += [m.weight, m.bias]
        return [p.detach().numpy() for p in out]

    def encode(self, enc_x, enc_t):
        # steps 1.. of the encoder window with the target of the step before
        x = torch.cat([enc_x[:, 1:], enc_t[:, :-1].unsqueeze(-1)], -1)
        _, state = self.rnn(x)
        return state

    def head_out(self, h):
        p = self.head(h)
        return p[..., 0], torch.nn.functional.softplus(p[..., 1]) + 1e-4

    def teacher(self, enc_x, enc_t, dec_x, target):
        state = self.encode(enc_x, enc_t)
        prev = torch.cat([enc_t[:, -1:], target[:, :-1]], 1)
        out, _ = self.rnn(self.adapter(torch.cat([dec_x, prev.unsqueeze(-1)], -1)), state)
        return self.head_out(out)

    def free(self, enc_x, enc_t, dec_x):
        state = self.encode(enc_x, enc_t)
        prev = enc_t[:, -1]
        means, scales = [], []
        for t in range(dec_x.shape[1]):
            out, state = self.rnn(self.adapter(torch.cat([dec_x[:, t:t + 1], prev.reshape(-1, 1, 1)], -1)), state)
            m, s = self.head_out(out)
            means.append(m)
            scales.append(s)
            prev = m.reshape(-1)
        return torch.cat(means, 1), torch.cat(scales, 1)


def nll(mean, scale, target):
    scale = scale.clamp_min(1e-6)
    return (torch.log(scale) + 0.5 * ((target - mean) / scale) ** 2 + 0.5 * math.log(2 * math.pi)).mean()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--device", default="cpu", choices=["cpu", "mps", "cuda"], help="run Ice on this device; the reference stays on the CPU")
    a = parser.parse_args()
    rng = np.random.default_rng(0)
    results, lines, cases = [], [], []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        specs = [  # enc, dec, enc_len, dec_len, hidden, layers, epochs, batch, lr, rows
            (2, 2, 5, 3, 6, 1, 1, 12, 0.01, 12), (2, 2, 5, 3, 6, 1, 5, 4, 0.01, 12), (3, 1, 8, 4, 8, 2, 4, 7, 0.005, 20),
            (1, 3, 4, 1, 5, 1, 6, 6, 0.01, 15), (2, 2, 3, 6, 10, 2, 3, 5, 0.01, 11)]
        for n, (enc, dec, enc_len, dec_len, hidden, layers, epochs, batch, lr, rows) in enumerate(specs):
            data = {
                "o": rng.standard_normal((rows, enc_len, enc)).astype(np.float32),
                "d": rng.standard_normal((rows, dec_len, dec)).astype(np.float32),
                "et": rng.standard_normal((rows, enc_len)).astype(np.float32),
                "t": rng.standard_normal((rows, dec_len)).astype(np.float32),
            }
            for k, v in data.items():
                write_array(folder / f"{k}{n}.bin", v)
            base = (f"ice.forecaster enc={enc} dec={dec} enc_len={enc_len} dec_len={dec_len} hidden={hidden} layers={layers} seed={n + 1} "
                    f"o={folder}/o{n}.bin d={folder}/d{n}.bin et={folder}/et{n}.bin t={folder}/t{n}.bin")
            lines.append(f"{base} batch={rows} epochs=1 lr=1e-9 out={folder}/init{n}")
            lines.append(f"{base} batch={batch} epochs={epochs} lr={lr} out={folder}/trained{n}")
            cases.append((f"encoder {enc_len} x {enc}, decoder {dec_len} x {dec}, hidden {hidden} x {layers}, {epochs} epochs of batch {batch}",
                          (enc, dec, hidden, layers, epochs, batch, lr), data))
        (folder / "cases.txt").write_text("\n".join(l + f" device={a.device}" for l in lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
        for n, (name, spec, data) in enumerate(cases):
            enc, dec, hidden, layers, epochs, batch, lr = spec
            row = {"model": name, "ok": False, "output": None, "stages": None, "note": ""}
            try:
                w0 = read_weights(f"{folder}/init{n}.fc.weights")
                model = Forecaster(enc, dec, hidden, layers)
                model.load(w0, layers)
                ox, dx, et, tg = (torch.from_numpy(data[k]) for k in ("o", "d", "et", "t"))
                opt = torch.optim.Adam([p for p in model.parameters() if p.requires_grad], lr=lr)
                for _ in range(epochs):
                    for i in range(0, ox.shape[0], batch):
                        sl = slice(i, i + batch)
                        m, s = model.teacher(ox[sl], et[sl], dx[sl], tg[sl])
                        loss = nll(m, s, tg[sl])
                        opt.zero_grad()
                        loss.backward()
                        opt.step()
                # the forward pass alone, at the starting weights: free-running forecast and its loss (what `assess` reports)
                start = Forecaster(enc, dec, hidden, layers)
                start.load(w0, layers)
                with torch.no_grad():
                    sm, ss = start.free(ox, et, dx)
                    start_loss = float(nll(sm, ss, tg))  # `assess` scores the free-running forecast
                d_start = max(float(np.max(np.abs(read_array(folder / f"init{n}.mean.bin") - sm.numpy()))),
                              float(np.max(np.abs(read_array(folder / f"init{n}.scale.bin") - ss.numpy()))),
                              abs(float((folder / f"init{n}.assess.txt").read_text()) - start_loss))
                got = read_weights(f"{folder}/trained{n}.fc.weights")
                d_w = max(float(np.max(np.abs(g - r))) for g, r in zip(got, model.flat(layers)))
                with torch.no_grad():
                    fm, fs = model.free(ox, et, dx)
                d_f = max(float(np.max(np.abs(read_array(folder / f"trained{n}.mean.bin") - fm.numpy()))),
                          float(np.max(np.abs(read_array(folder / f"trained{n}.scale.bin") - fs.numpy()))))
                row["output"], row["stages"] = d_w, max(d_f, d_start)
                row["note"] = f"forward at the starting weights {d_start:.1e}"
                row["ok"] = max(d_w, d_f, d_start) <= (TOLERANCE if a.device == "cpu" else GPU_TOLERANCE) and (folder / f"trained{n}.device").read_text().strip() == a.device
                moved = max(float(np.max(np.abs(g - r))) for g, r in zip(got, w0))
                if moved < 1e-3:
                    row["ok"], row["note"] = False, "the weights barely moved"
            except Exception as e:  # noqa: BLE001
                row["note"] = f"{type(e).__name__}: {e}"[:200]
            results.append(row)
    for r in results:
        print(("ok   " if r["ok"] else "FAIL ") + r["model"], r["output"], r["stages"], r["note"])
    if a.json:
        Path(a.json).write_text(json.dumps(results, indent=1))
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python
"""Ice's ActionValueAgent against a hand-written dueling double-Q learning step in torch.

The agent is a dueling network (shared ReLU layers, a value head and an advantage head combined as value + advantage - mean advantage),
trained on stored transitions with a target network that copies the online one every few updates, a double-estimate target
(the online network picks the next action, the target network scores it), a Huber or squared loss, and Adam.

The starting weights are read from an agent trained for one update at a learning rate of 1e-9; the same transitions are then
trained for K epochs by the agent and by torch from those weights, and both networks (online and target) are compared.

    python agent_parity.py <path to ice_parity_runner> [--json out.json]
"""

import argparse
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch

sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent / "NodeK" / "parity" / "modules"))
from framework import write_array  # noqa: E402

TOLERANCE = 5e-5  # float32 training on the CPU
GPU_TOLERANCE = 5e-4  # float32 training on a GPU


def read_weights(path):
    lines = Path(path).read_text().splitlines()
    out, i = [], 0
    body = [l for l in lines if l.startswith("param_") and not l.startswith("param_count")]
    for k in range(0, len(body), 2):
        shape = [int(float(x)) for x in body[k].partition("=")[2].split()]
        out.append(np.array([float(x) for x in body[k + 1].partition("=")[2].split()]).reshape(shape))
    return out


class Tower(torch.nn.Module):
    def __init__(self, obs, actions, hidden, layers):
        super().__init__()
        self.hidden = torch.nn.ModuleList([torch.nn.Linear(obs if i == 0 else hidden, hidden) for i in range(layers)])
        self.value = torch.nn.Linear(hidden, 1)
        self.advantage = torch.nn.Linear(hidden, actions)

    def forward(self, x):
        for layer in self.hidden:
            x = torch.relu(layer(x))
        a = self.advantage(x)
        return self.value(x) + a - a.mean(1, keepdim=True)

    def load(self, weights):
        mods = list(self.hidden) + [self.value, self.advantage]
        with torch.no_grad():
            for m, (w, b) in zip(mods, zip(weights[0::2], weights[1::2])):
                m.weight.copy_(torch.from_numpy(w))
                m.bias.copy_(torch.from_numpy(b))

    def flat(self):
        return [p.detach().numpy() for m in list(self.hidden) + [self.value, self.advantage] for p in (m.weight, m.bias)]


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
        specs = [(4, 3, 8, 2, 0.99, 1, 1000, 1, 40, 0.01, 0, 40), (4, 3, 8, 2, 0.99, 1, 1000, 1, 40, 0.01, 1, 40), (4, 3, 8, 1, 0.99, 1, 1000, 2, 40, 0.01, 0, 40),  # obs, actions, hidden, layers, discount, double, sync, epochs, batch, lr, huber, rows
            (4, 3, 8, 2, 0.99, 1, 4, 3, 8, 0.01, 1, 40), (5, 2, 6, 1, 0.9, 0, 3, 4, 7, 0.005, 1, 33), (3, 4, 10, 3, 0.95, 1, 1, 2, 10, 0.01, 0, 30),
            (6, 5, 12, 2, 0.8, 0, 50, 3, 16, 0.02, 0, 48), (4, 3, 8, 2, 0.99, 1, 2, 6, 5, 0.003, 1, 23)]
        for n, (obs, actions, hidden, layers, discount, double, sync, epochs, batch, lr, huber, rows) in enumerate(specs):
            o = (rng.standard_normal((rows, obs)) * 2).astype(np.float32)
            nxt = (rng.standard_normal((rows, obs)) * 2).astype(np.float32)
            act = rng.integers(0, actions, rows).astype(np.int64)
            rew = (rng.standard_normal(rows) * 3).astype(np.float32)
            done = (rng.random(rows) < 0.2).astype(np.float32)
            for k, v in (("o", o), ("a", act), ("r", rew), ("n", nxt), ("d", done)):
                write_array(folder / f"{k}{n}.bin", v)
            base = (f"ice.agent obs={obs} actions={actions} hidden={hidden} layers={layers} discount={discount} double={double} sync={sync} seed={n + 1} "
                    f"batch={rows} huber={huber} o={folder}/o{n}.bin a={folder}/a{n}.bin r={folder}/r{n}.bin n={folder}/n{n}.bin d={folder}/d{n}.bin")
            lines.append(f"{base} epochs=1 lr=1e-9 out={folder}/init{n}")
            lines.append(f"{base.replace(f'batch={rows}', f'batch={batch}')} epochs={epochs} lr={lr} out={folder}/trained{n}")
            cases.append((f"obs {obs}, {actions} actions, hidden {hidden} x {layers}, discount {discount}, double={double}, sync {sync}, "
                          f"{epochs} epochs of batch {batch}, {'Huber' if huber else 'squared'} loss", (obs, actions, hidden, layers, discount, double, sync, epochs, batch, lr, huber),
                          (o, act, rew, nxt, done)))
        (folder / "cases.txt").write_text("\n".join(l + f" device={a.device}" for l in lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
        for n, (name, spec, data) in enumerate(cases):
            obs, actions, hidden, layers, discount, double, sync, epochs, batch, lr, huber = spec
            row = {"model": name, "ok": False, "output": None, "stages": None, "note": ""}
            try:
                for tag in ("init", "trained"):
                    if (folder / f"{tag}{n}.err").exists():
                        raise RuntimeError("runner: " + (folder / f"{tag}{n}.err").read_text().replace("\n"," | ")[:1500])
                w0 = read_weights(f"{folder}/init{n}.agent.online.weights")
                online, target = Tower(obs, actions, hidden, layers), Tower(obs, actions, hidden, layers)
                online.load(w0)
                target.load(w0)
                o, act, rew, nxt, done = (torch.from_numpy(x) for x in data)
                opt = torch.optim.Adam(online.parameters(), lr=lr)
                steps = 0
                for _ in range(epochs):
                    for i in range(0, o.shape[0], batch):
                        sl = slice(i, i + batch)
                        q = online(o[sl]).gather(1, act[sl].reshape(-1, 1)).reshape(-1)
                        with torch.no_grad():
                            if double:
                                best = online(nxt[sl]).argmax(1, keepdim=True)
                                nv = target(nxt[sl]).gather(1, best).reshape(-1)
                            else:
                                nv = target(nxt[sl]).amax(1)
                            y = rew[sl] + (1 - done[sl]) * discount * nv
                        loss = torch.nn.functional.smooth_l1_loss(q, y) if huber else torch.nn.functional.mse_loss(q, y)
                        opt.zero_grad()
                        loss.backward()
                        opt.step()
                        steps += 1
                        if steps % sync == 0:
                            target.load_state_dict(copy.deepcopy(online.state_dict()))
                got_online = read_weights(f"{folder}/trained{n}.agent.online.weights")
                got_target = read_weights(f"{folder}/trained{n}.agent.target.weights")
                d_on = max(float(np.max(np.abs(g - r))) for g, r in zip(got_online, online.flat()))
                d_tg = max(float(np.max(np.abs(g - r))) for g, r in zip(got_target, target.flat()))
                row["output"], row["stages"] = d_on, d_tg
                if max(d_on, d_tg) > (TOLERANCE if a.device == "cpu" else GPU_TOLERANCE):
                    row["note"] = "per tensor: " + " ".join(f"{float(np.max(np.abs(g - r))):.1e}" for g, r in zip(got_online, online.flat()))
                row["ok"] = max(d_on, d_tg) <= (TOLERANCE if a.device == "cpu" else GPU_TOLERANCE) and (folder / f"trained{n}.device").read_text().strip() == a.device
                moved = max(float(np.max(np.abs(g - r))) for g, r in zip(got_online, w0))
                if moved < 1e-3:
                    row["ok"], row["note"] = False, "the weights barely moved"
            except Exception as e:  # noqa: BLE001
                row["note"] = f"{type(e).__name__}: {e}"[:1800]
            results.append(row)
    for r in results:
        print(("ok   " if r["ok"] else "FAIL ") + r["model"], r["output"], r["stages"], r["note"])
    if a.json:
        Path(a.json).write_text(json.dumps(results, indent=1))
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python
"""The whole temporal fusion transformer, judged on its results rather than on its internals.

Ice's `TemporalFusionTransformer` is built from the published design with its own variable-selection and attention blocks, so it is
not compared weight by weight. Instead a forecasting task is made whose true conditional quantiles are known exactly, and what a
forecaster is for is measured: how close its quantiles are to the true ones, whether they cover the right share of outcomes, whether
they stay in order, and whether the width of the band follows the noise. pytorch-forecasting's `TemporalFusionTransformer` is trained
on the same windows with the same settings, and a model that ignores the inputs (the quantiles of the training targets) is the floor.

Task: every window has a static level in [-1, 1]; the encoder shows the level observed with noise at each past step; the decoder
shows, for each future step, its position in the horizon and a regime flag (0 or 1). The target is
`level + 0.5 * position + sigma * noise` with `sigma = 0.1 + 0.4 * regime` and standard normal noise, so the true quantile q is
`level + 0.5 * position + sigma * z_q`.

    python tft_results.py <path to ice_parity_runner> [--json out.json]

needs pytorch-forecasting and lightning (set PYTHONPATH to where they are installed).
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from statistics import NormalDist

import numpy as np
import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "NodeK" / "parity" / "modules"))
from framework import read_array, write_array  # noqa: E402

E, H = 12, 6
QUANTILES = (0.1, 0.5, 0.9)
Z = np.array([NormalDist().inv_cdf(q) for q in QUANTILES])


def windows(n, rng):
    level = rng.uniform(-1, 1, n)
    obs = level[:, None] + 0.05 * rng.standard_normal((n, E))
    pos = np.tile(np.arange(1, H + 1) / H, (n, 1))
    regime = rng.integers(0, 2, (n, H)).astype(np.float64)
    sigma = 0.1 + 0.4 * regime
    mean = level[:, None] + 0.5 * pos
    target = mean + sigma * rng.standard_normal((n, H))
    return dict(level=level, obs=obs, pos=pos, regime=regime, sigma=sigma, mean=mean, target=target)


def ice_files(w, folder, tag):
    f = np.float32
    write_array(folder / f"{tag}s.bin", w["level"][:, None].astype(f))
    write_array(folder / f"{tag}e.bin", w["obs"][:, :, None].astype(f))
    write_array(folder / f"{tag}d.bin", np.stack([w["pos"], w["regime"]], -1).astype(f))
    write_array(folder / f"{tag}t.bin", w["target"].astype(f))


def pinball(pred, target):
    """Mean pinball loss per quantile; `pred` is [N, H, 3]."""
    d = target[:, :, None] - pred
    q = np.array(QUANTILES)
    return np.maximum(q * d, (q - 1) * d).mean((0, 1))


def summary(pred, w):
    order = np.diff(pred, axis=-1)
    width = pred[:, :, 2] - pred[:, :, 0]
    return {
        "pinball": [float(v) for v in pinball(pred, w["target"])],
        "coverage": [float(((w["target"] <= pred[:, :, k]).mean())) for k in range(3)],
        "crossing": float((order < 0).any(-1).mean()),
        "median_error": float(np.abs(pred[:, :, 1] - w["mean"]).mean()),
        "width_ratio": float(width.mean() / (2 * 1.2816 * w["sigma"]).mean()),
        "width_correlation": float(np.corrcoef(width.ravel(), w["sigma"].ravel())[0, 1]) if width.std() > 0 else 0.0,
    }


def train_reference(train, val, test, seed, epochs, batch, lr, hidden, heads):
    import lightning.pytorch as pl
    import pandas as pd
    from pytorch_forecasting import TemporalFusionTransformer, TimeSeriesDataSet
    from pytorch_forecasting.data import TorchNormalizer
    from pytorch_forecasting.metrics import QuantileLoss

    def frame(w, offset):
        rows = []
        n = len(w["level"])
        for i in range(n):
            for t in range(E + H):
                enc = t < E
                rows.append((str(offset + i), t, w["obs"][i, t] if enc else w["target"][i, t - E], w["level"][i],
                             0.0 if enc else w["pos"][i, t - E], 0.0 if enc else w["regime"][i, t - E]))
        return pd.DataFrame(rows, columns=["series", "time_idx", "target", "level", "pos", "regime"])

    parts = [frame(train, 0), frame(val, 10**6), frame(test, 2 * 10**6)]
    full = pd.concat(parts[:1])
    ds = TimeSeriesDataSet(full, time_idx="time_idx", target="target", group_ids=["series"], min_encoder_length=E, max_encoder_length=E,
                           min_prediction_length=H, max_prediction_length=H, static_reals=["level"],
                           time_varying_known_reals=["pos", "regime"], time_varying_unknown_reals=["target"],
                           target_normalizer=TorchNormalizer(method="identity", center=False), add_relative_time_idx=False,
                           add_target_scales=False, add_encoder_length=False)
    val_ds = TimeSeriesDataSet.from_dataset(ds, parts[1], predict=False, stop_randomization=True)
    test_ds = TimeSeriesDataSet.from_dataset(ds, parts[2], predict=False, stop_randomization=True)
    pl.seed_everything(seed, workers=False)
    model = TemporalFusionTransformer.from_dataset(ds, learning_rate=lr, hidden_size=hidden, attention_head_size=heads, dropout=0.0,
                                                   hidden_continuous_size=hidden // 2, loss=QuantileLoss(list(QUANTILES)),
                                                   reduce_on_plateau_patience=1000)
    trainer = pl.Trainer(max_epochs=epochs, accelerator="cpu", enable_progress_bar=False, enable_model_summary=False, logger=False,
                         enable_checkpointing=False, gradient_clip_val=1.0)
    trainer.fit(model, ds.to_dataloader(train=True, batch_size=batch, num_workers=0), val_ds.to_dataloader(train=False, batch_size=256, num_workers=0))
    out = model.predict(test_ds.to_dataloader(train=False, batch_size=256, num_workers=0), mode="quantiles", trainer_kwargs=dict(accelerator="cpu", enable_progress_bar=False))
    return out.numpy()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--device", default="cpu", choices=["cpu", "mps", "cuda"], help="train Ice on this device (pytorch-forecasting stays on the CPU)")
    parser.add_argument("--seeds", type=int, default=3)
    parser.add_argument("--rows", type=int, default=3000)
    parser.add_argument("--epochs", type=int, default=30)
    a = parser.parse_args()
    batch, lr, hidden, heads = 64, 1e-3, 16, 2
    results = []
    for seed in range(1, a.seeds + 1):
        rng = np.random.default_rng(seed)
        train, val, test = windows(a.rows, rng), windows(a.rows // 5, rng), windows(a.rows // 2, rng)
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            for tag, w in (("", train), ("v", val), ("t", test)):
                ice_files(w, folder, tag)
            line = (f"ice.tft enc_len={E} dec_len={H} hidden={hidden} heads={heads} epochs={a.epochs} batch={batch} lr={lr} seed={seed} "
                    f"s={folder}/s.bin e={folder}/e.bin d={folder}/d.bin t={folder}/t.bin vs={folder}/vs.bin ve={folder}/ve.bin "
                    f"vd={folder}/vd.bin vt={folder}/vt.bin ts={folder}/ts.bin te={folder}/te.bin td={folder}/td.bin out={folder}/run device={a.device}")
            (folder / "cases.txt").write_text(line + "\n")
            subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
            ran_on = (folder / "run.device").read_text().strip()
            assert ran_on == a.device, f"ran on {ran_on}"
            ice = read_array(folder / "run.q.bin").astype(np.float64)
            attn = read_array(folder / "run.attn.bin") if (folder / "run.attn.bin").exists() else None
        ref = train_reference(train, val, test, seed, a.epochs, batch, lr, hidden, heads).astype(np.float64)
        flat = np.quantile(train["target"], QUANTILES)
        floor = np.broadcast_to(flat, (len(test["level"]), H, 3)).copy()
        truth = test["mean"][:, :, None] + test["sigma"][:, :, None] * Z
        row = {"device": a.device, "seed": seed, "rows": a.rows, "epochs": a.epochs,
               "attention_sums_to_one": None if attn is None else float(np.abs(attn.sum(-1) - 1).max()),
               "ice": summary(ice, test), "pytorch_forecasting": summary(ref, test), "floor": summary(floor, test), "truth": summary(truth, test)}
        results.append(row)
        print(json.dumps({k: row[k] for k in ("seed", "attention_sums_to_one")}), "ice pinball", np.round(row["ice"]["pinball"], 4),
              "pf", np.round(row["pytorch_forecasting"]["pinball"], 4), "truth", np.round(row["truth"]["pinball"], 4),
              "floor", np.round(row["floor"]["pinball"], 4), "coverage ice", np.round(row["ice"]["coverage"], 3), "pf", np.round(row["pytorch_forecasting"]["coverage"], 3))
    if a.json:
        Path(a.json).write_text(json.dumps(results, indent=1))


if __name__ == "__main__":
    main()

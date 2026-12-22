#!/usr/bin/env python
"""Ice's TextJudge against torch.

TextJudge is a bag of word embeddings: each document is the mean of its words' embedding rows, a linear layer turns that into one
score per label, and the model is trained with cross-entropy and Adam on the whole data set at once. Its oracle is exactly that
in torch (EmbeddingBag with mode "mean", Linear, cross_entropy, Adam).

The starting weights are read from a model trained for one step with a learning rate of 1e-9 (too small to move a float32 weight),
the same texts are then trained for K steps by TextJudge and by torch from those starting weights, and the weights are compared.
The Hugging Face tokenizers are not used: TextJudge splits text with NodeB's tokenizer, which the NodeB tests cover.

    python text_judge_parity.py <path to ice_parity_runner> [--json out.json]
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch

TOLERANCE = 2e-5  # float32 training on the CPU
GPU_TOLERANCE = 2e-4  # float32 training on a GPU


def parse(path):
    kv = {}
    for line in Path(path).read_text().splitlines()[1:]:
        k, _, v = line.partition("=")
        kv[k] = v.strip('"')
    stage = {}
    for i in range(int(kv["stage_count"])):
        k, _, v = kv[f"stage.{i}"].partition("=")
        stage[k] = v
    n = int(stage["sequence_vocab_count"])
    vocab = [bytes.fromhex(stage[f"sequence_vocab_{i}"]).decode() for i in range(n)]
    emb = np.array([[float(x) for x in stage[f"sequence_embed_{i}"].split()] for i in range(n)])
    c = int(stage["sequence_cls_weight_count"])
    w = np.array([[float(x) for x in stage[f"sequence_cls_weight_{i}"].split()] for i in range(c)])
    b = np.array([float(x) for x in stage["sequence_cls_bias"].split()])
    labels = [bytes.fromhex(stage[f"label_{i}"]).decode() for i in range(int(stage["label_count"]))]
    return vocab, emb, w, b, labels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner")
    parser.add_argument("--json")
    parser.add_argument("--device", default="cpu", choices=["cpu", "mps", "cuda"], help="run Ice on this device; the reference stays on the CPU")
    a = parser.parse_args()
    rng = np.random.default_rng(0)
    results = []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        lines, cases = [], []
        for n, (classes, width, steps, lr, docs) in enumerate(((2, 4, 1, 0.01, 12), (2, 8, 20, 0.01, 30), (3, 6, 10, 0.05, 25), (4, 16, 30, 0.003, 40), (3, 5, 50, 0.02, 9))):
            words = [f"w{i}" for i in range(30)]
            texts, labels = [], []
            for d in range(docs):
                k = int(rng.integers(1, 7))
                texts.append(" ".join(rng.choice(words, k)))
                labels.append(f"class{d % classes}")
            (folder / f"t{n}.txt").write_text("\n".join(texts) + "\n")
            (folder / f"l{n}.txt").write_text("\n".join(labels) + "\n")
            for tag, e, rate in (("init", 1, "1e-9"), ("trained", steps, repr(lr))):
                lines.append(f"ice.text_judge texts={folder}/t{n}.txt labels={folder}/l{n}.txt width={width} seed={n + 3} epochs={e} lr={rate} out={folder}/{tag}{n}")
            cases.append((f"{classes} labels, width {width}, {docs} documents, {steps} steps at {lr}", texts, labels, steps, lr))
        (folder / "cases.txt").write_text("\n".join(l + f" device={a.device}" for l in lines) + "\n")
        subprocess.run([a.runner, str(folder / "cases.txt")], check=True)
        for n, (name, texts, labels, steps, lr) in enumerate(cases):
            row = {"model": name, "ok": False, "output": None, "stages": None, "note": ""}
            try:
                vocab, emb0, w0, b0, label_order = parse(folder / f"init{n}.judge")
                _, emb1, w1, b1, _ = parse(folder / f"trained{n}.judge")
                index = {w: i for i, w in enumerate(vocab)}
                bag = torch.nn.EmbeddingBag(len(vocab), emb0.shape[1], mode="mean").double()
                head = torch.nn.Linear(emb0.shape[1], len(label_order)).double()
                with torch.no_grad():
                    bag.weight.copy_(torch.from_numpy(emb0))
                    head.weight.copy_(torch.from_numpy(w0.T))
                    head.bias.copy_(torch.from_numpy(b0))
                ids = [torch.tensor([index[t] for t in text.split()]) for text in texts]
                offsets = torch.tensor([0] + [len(i) for i in ids[:-1]]).cumsum(0)
                flat = torch.cat(ids)
                target = torch.tensor([label_order.index(l) for l in labels])
                opt = torch.optim.Adam(list(bag.parameters()) + list(head.parameters()), lr=lr)
                for _ in range(steps):
                    opt.zero_grad()
                    torch.nn.functional.cross_entropy(head(bag(flat, offsets)), target).backward()
                    opt.step()
                diffs = [np.max(np.abs(emb1 - bag.weight.detach().numpy())), np.max(np.abs(w1 - head.weight.detach().numpy().T)),
                         np.max(np.abs(b1 - head.bias.detach().numpy()))]
                row["output"], row["ok"] = float(max(diffs)), float(max(diffs)) <= (TOLERANCE if a.device == "cpu" else GPU_TOLERANCE)
                moved = float(np.max(np.abs(emb1 - emb0)))
                if moved < 1e-4:
                    row["ok"], row["note"] = False, "the weights did not move"
            except Exception as e:  # noqa: BLE001
                row["note"] = f"{type(e).__name__}: {e}"[:200]
            results.append(row)
    for r in results:
        print(("ok   " if r["ok"] else "FAIL ") + r["model"], r["output"], r["note"])
    if a.json:
        Path(a.json).write_text(json.dumps(results, indent=1))
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

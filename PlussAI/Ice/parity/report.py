#!/usr/bin/env python
"""Writes the Ice parity report (Markdown).

    python report.py <equivalence table .tsv> <model results .json> ../../../Benchmarks/PlussAI/ICE_PARITY.md [tft.json text.json forecaster.json outline.json agent.json bench.json tftresults.json [device:outline.json:tft.json:gpu_name,...]]

The table comes from the ice_nodek_equivalence_test (set ICE_EQUIVALENCE_TABLE to a file before running it) and the model
results from model_parity.py --json. Every number in the tables comes from those two files.
"""

import json
import numpy as np
import sys
from pathlib import Path

INTRO = """# Ice against NodeK, torchvision and the reference loops

Ice is the layer of `pluss::ai::ice` that trains and runs models: `Model::learn`, the `Coach`, callbacks, checkpoints, and a
set of ready-made models. It is built on NodeK (the modules, losses and optimizers of `pluss::ai::nn`) and, for its image models, on
the ops of NodeV. This report asks whether Ice does what its options say and nothing else: **does a run through Ice end with
the same weights as the same run written out by hand with NodeK, and does an Ice model compute what the reference
implementation of that model computes?**

Companion reports: [NodeK against torch and TensorFlow](NODEK_PARITY.md), which establishes that the NodeK pieces Ice uses
(losses, optimizers) agree with torch and TensorFlow; [lymph against classic](LYMPH_REPORT.md), the same question one level up.

## How a case is checked

| part | how |
|---|---|
| Training | Two copies of the same model start from the same weights (float64, CPU). One is trained with `Model::learn`. The other is trained by a loop written in the test with NodeK only: it builds the batches, computes the loss, adds the penalties, divides by the accumulation window, calls the NodeK optimizer, and applies the early stopping rule. The weights, the training loss of every epoch and the validation loss of every epoch must agree to 1e-11. |
| Resuming | A run of N epochs is compared with a run of 3 epochs that is stopped, then resumed from its checkpoint for the rest. The weights must agree to 1e-11 and the resumed run must train exactly the remaining epochs. |
| Models | The reference model is built with torchvision, given random weights (batch-norm statistics included) and run in float64. Its weights are written to a `.safetensors` file under the names Ice uses, loaded into the Ice model (every parameter and buffer must be found with the right shape), and the same input is run in evaluation mode. The output and the output of every stage must agree to 1e-9 (relative to `max(abs(reference), 1)`). |

The test is [`ice_nodek_equivalence_test.cpp`](../../PlussAI/test/ice_nodek_equivalence_test.cpp); the model comparison is
[`model_parity.py`](../../PlussAI/Ice/parity/model_parity.py) with its runner [`runner.cpp`](../../PlussAI/Ice/parity/runner.cpp).
Measured on one machine (Apple silicon, CPU), against torch 2.13 and torchvision 0.21.

"""

FINDINGS = [
    ("`Coach::learn` with `accumulation_steps` > 1",
     "When the number of batches in an epoch was not a multiple of `accumulation_steps`, the batches of the last, shorter window after the first were divided by the number of batches left in the epoch instead of by the size of the window. With 5 batches and `accumulation_steps` 3 the last two batches were weighted 1/2 and 1 instead of 1/2 and 1/2.",
     "Every window is the average of its own batches. Covered by \"accumulation 3, 4, 5, 7\"."),
    ("`TensorSource`, `DataSetSource` with `shuffle`",
     "The rows were shuffled once, so every epoch visited them in the same order. `loader::DataLoader` (and the usual convention) reshuffles each epoch.",
     "Epoch `e` is shuffled with `seed + e`, in both sources. Covered by \"shuffle, 4 epochs\" and the resume cases."),
    ("`val_loss` and `assess` with `l1_penalty` / `l2_penalty`",
     "The penalties on the weights were added to the validation loss during training, but not to the loss `assess` reports, so the same model on the same data had two different \"losses\". The early-stopping monitor also saw the penalty.",
     "The penalties belong to the training objective only; validation and test losses are the loss alone. Covered by \"validation loss with penalties\"."),
]

NOT_YET = [
    ("`ice::models::TemporalFusionTransformer`, weight for weight", "its variable-selection and attention blocks are different designs from pytorch-forecasting's, so only the gating blocks and the loss are compared by value; the whole model is judged on its results"),
    ("Callbacks other than early stopping, and `save`/`load` of the models other than `Outline`", "covered by the existing Ice tests but not yet by a differential test; the `Outline` round trip is in the standardization and early-stopping part"),
]


def fmt(x):
    if x in ("-", None):
        return "none"
    v = float(x)
    return "0" if v == 0 else f"{v:.1e}"


def tft_section(out, runs, device_label=None, device=None):
    seeds = len(runs)
    sfx = "" if device_label is None else f"_{device}"
    where = "" if device_label is None else f" (Ice on {device_label.split(',')[0]})"

    def mean(model, key):
        return np.mean([r[model][key] for r in runs], axis=0)

    names = [("truth", "True conditional quantiles"), ("ice", "Ice `TemporalFusionTransformer`"),
             ("pytorch_forecasting", "pytorch-forecasting `TemporalFusionTransformer`"), ("floor", "No inputs (quantiles of the training targets)")]
    out.append(f"### Temporal fusion transformer, whole model, judged on its results{where}\n")
    if device_label is None:
        out.append("Ice's model is built from the published design with its own variable-selection and attention blocks, so it is not compared "
                   "weight by weight. A forecasting task is made whose true conditional quantiles are known exactly, and the results that a "
                   "forecaster is for are measured on windows it has not seen. Every window has a static level, an encoder that shows the level "
                   "with noise at each of 12 past steps, and a decoder that gives, for each of 6 future steps, its position and a regime flag; "
                   "the target is the level plus half the position plus noise whose size is 0.1 or 0.5 by regime, so the true quantiles follow "
                   f"from the inputs. {runs[0]['rows']} training windows, {runs[0]['rows'] // 5} for validation, {runs[0]['rows'] // 2} for the "
                   f"test; both models get the same windows, hidden size 16, 2 attention heads, no dropout, batch 64, Adam at 1e-3, gradient "
                   f"clipping at 1 and {runs[0]['epochs']} epochs, on the CPU; the numbers are the mean of {seeds} seeds. The program is "
                   "[`tft_results.py`](../../PlussAI/Ice/parity/tft_results.py).\n")
    else:
        out.append(f"The same task, windows and settings as @@REF[tftloss], with Ice training and forecasting on the {device_label} GPU "
                   f"(pytorch-forecasting and the true quantiles are unchanged); mean of {seeds} seeds.\n")
    out.append(f"@@TABLE[tftloss{sfx}] Accuracy: temporal fusion transformer{where}, pinball loss on unseen windows (lower is better)\n")
    out.append("| model | loss at 0.1 | loss at 0.5 | loss at 0.9 | mean | above the true quantiles |")
    out.append("|---|---|---|---|---|---|")
    base = float(np.mean(mean("truth", "pinball")))
    for key, label in names:
        p = mean(key, "pinball")
        out.append(f"| {label} | {p[0]:.4f} | {p[1]:.4f} | {p[2]:.4f} | {np.mean(p):.4f} | {100 * (np.mean(p) / base - 1):+.1f}% |")
    out.append("\nThe loss of the true quantiles is the lowest any forecaster can reach on this task; the last column is how far above it a model is.\n")
    out.append(f"@@TABLE[tftshape{sfx}] Accuracy: temporal fusion transformer{where}, calibration and behaviour of the quantiles\n")
    out.append("| model | share below the 0.1 quantile (ideal 0.10) | below the 0.5 quantile (0.50) | below the 0.9 quantile (0.90) | forecasts with crossing quantiles | median error against the true mean | width of the 0.1 to 0.9 band against the true width | correlation of band width with the noise |")
    out.append("|---|---|---|---|---|---|---|---|")
    for key, label in names:
        c = mean(key, "coverage")
        out.append(f"| {label} | {c[0]:.3f} | {c[1]:.3f} | {c[2]:.3f} | {mean(key, 'crossing'):.3f} | {mean(key, 'median_error'):.3f} | "
                   f"{mean(key, 'width_ratio'):.2f} | {mean(key, 'width_correlation'):.2f} |")
    worst = max(r["attention_sums_to_one"] for r in runs if r["attention_sums_to_one"] is not None)
    out.append(f"\n@@REF[tftloss{sfx}] says how close each model is to the best possible loss and @@REF[tftshape{sfx}] whether its quantiles can be trusted. "
               f"The attention weights Ice returns sum to one over the positions attended to (largest deviation {worst:.1e}).\n")



def main():
    rows = [line.rstrip("\n").split("\t") for line in Path(sys.argv[1]).read_text().splitlines() if line]
    models = json.loads(Path(sys.argv[2]).read_text())
    out = [INTRO]
    training = [r for r in rows if r[0] == "training"]
    resume = [r for r in rows if r[0] == "resume"]
    ok_t = sum(1 for r in training if all(float(v) <= 1e-11 for v in r[2:] if v != "-"))
    ok_r = sum(1 for r in resume if float(r[2]) <= 1e-11)
    unets = [m for m in models if m["model"].startswith("UNet")]
    models = [m for m in models if not m["model"].startswith("UNet")]
    ok_m = sum(1 for m in models if m["ok"])
    ok_u = sum(1 for m in unets if m["ok"])
    out.append("## Accuracy\n")
    out.append("Tables in this part say whether Ice returns the same numbers as its reference. Each number is a difference, so smaller is better. @@REF[summary] counts the comparisons of each kind and @@REF[fixed] lists what the audit found and fixed. Training is in @@REF[training], resuming in @@REF[resume], the image models in @@REF[images], the U-Net in @@REF[unet], and the transformer blocks, TextJudge, forecaster and agent in @@REF[tft], @@REF[text], @@REF[forecaster] and @@REF[agent], and standardization, early stopping and save/load in @@REF[outline]. The whole temporal fusion transformer is judged on its results in @@REF[tftloss] and @@REF[tftshape].@@GPUREFS\n")
    out.append("### Summary\n")
    out.append("@@TABLE[summary] Accuracy: agreement of every Ice comparison, by kind\n")
    out.append("| what | cases | agree |")
    out.append("|---|---|---|")
    out.append(f"| Training against the hand-written NodeK loop | {len(training)} | {ok_t} / {len(training)} |")
    out.append(f"| Resuming from a checkpoint against the uninterrupted run | {len(resume)} | {ok_r} / {len(resume)} |")
    out.append(f"| Image models against torchvision | {len(models)} | {ok_m} / {len(models)} |")
    out.append(f"| U-Net against the Pytorch-UNet layout written in torch | {len(unets)} | {ok_u} / {len(unets)} |")
    for k, label in enumerate(["Temporal fusion transformer blocks against pytorch-forecasting", "TextJudge against torch",
                               "Autoregressive forecaster against a hand-written torch forecaster", "Standardization, early stopping and save/load against a torch loop", "Action-value agent against a hand-written dueling double-Q step"]):
        if len(sys.argv) > 4 + k:
            xs = json.loads(Path(sys.argv[4 + k]).read_text())
            out.append(f"| {label} | {len(xs)} | {sum(1 for m in xs if m['ok'])} / {len(xs)} |")
    out.append("")
    out.append("### What the audit found and fixed\n")
    out.append("@@TABLE[fixed] Accuracy: differences found and fixed\n")
    out.append("| # | where | what differed | resolution |")
    out.append("|---|---|---|---|")
    for i, (where, what, fix) in enumerate(FINDINGS, 1):
        out.append(f"| {i} | {where} | {what} | {fix} |")
    out.append("")
    out.append("The optimizers and losses Ice calls are the NodeK ones; the differences found in them (SGD dampening on the first step, `amsgrad`, "
               "the leaky-ReLU gradient at 0, cross-entropy label smoothing with class weights) are in the table of "
               "[the NodeK report](NODEK_PARITY.md).\n")
    out.append("### Training against the hand-written NodeK loop\n")
    out.append("Each row is one run of 3 to 12 epochs on 23 rows (batches of 5, so the last batch is short) with a small two-layer network. "
               "The columns are the largest absolute difference over all weights, over the training loss of every epoch, and over the "
               "validation loss of every epoch.\n")
    out.append("@@TABLE[training] Accuracy: Ice training against the hand-written NodeK loop, largest absolute difference\n")
    out.append("| case | weights | training loss | validation loss | verdict |")
    out.append("|---|---|---|---|---|")
    for _, name, w, t, v in training:
        good = all(float(x) <= 1e-11 for x in (w, t) + (() if v == "-" else (v,)))
        out.append(f"| {name} | {fmt(w)} | {fmt(t)} | {fmt(v)} | {'agrees' if good else '**differs**'} |")
    out.append("")
    out.append("### Resuming from a checkpoint\n")
    out.append("@@TABLE[resume] Accuracy: resumed run against the uninterrupted run, largest absolute difference\n")
    out.append("| case | weights after the resumed run | verdict |")
    out.append("|---|---|---|")
    for _, name, w, _, _ in resume:
        out.append(f"| {name} | {fmt(w)} | {'agrees' if float(w) <= 1e-11 else '**differs**'} |")
    out.append("")
    out.append("### Image models against torchvision\n")
    out.append("@@TABLE[images] Accuracy: image models against torchvision, largest difference\n")
    out.append("| model | output | every stage | verdict |")
    out.append("|---|---|---|---|")
    for m in models:
        out.append(f"| {m['model']} | {fmt(m['output'])} | {fmt(m['stages'])} | {'agrees' if m['ok'] else '**differs** ' + m['note']} |")
    out.append("")
    out.append("### U-Net\n")
    out.append("`ice::models::UNet` has no counterpart in torch or torchvision, so the oracle is the widely used Pytorch-UNet layout written out "
               "in torch: two 3x3 convolutions (no bias) each followed by batch norm and ReLU at every level, 2x2 max-pooling down, a 2x2 "
               "stride-2 transposed convolution up, the skipped feature map concatenated in front of the upsampled one, and a 1x1 "
               "convolution at the end. The weights are copied by name, evaluation mode, float64, input 2 x channels x size x size.\n")
    out.append("@@TABLE[unet] Accuracy: U-Net against the Pytorch-UNet layout in torch, largest difference\n")
    out.append("| model | output | verdict |")
    out.append("|---|---|---|")
    for m in unets:
        out.append(f"| {m['model']} | {fmt(m['output'])} | {'agrees' if m['ok'] else '**differs** ' + m['note']} |")
    out.append("")
    extra = [("Temporal fusion transformer blocks against pytorch-forecasting", "The gated residual network, the gated add-and-norm block and the quantile loss, in float64. "
              "pytorch-forecasting's quantile loss is twice the pinball loss, so its value is halved before comparing."),
             ("TextJudge against torch", "A bag of word embeddings (mean of each document's rows), a linear layer, cross-entropy and Adam on the whole data set, trained for K steps from the same starting weights; float32 training, so the tolerance is 2e-5."),
             ("Autoregressive forecaster against a hand-written recurrent forecaster in torch", "An LSTM over the encoder window (step features and the previous target), a linear adapter for the decoder step, a linear head giving a mean and a scale (softplus plus 1e-4), Gaussian negative log-likelihood, Adam. Compared: the free-running forecast and its loss at the starting weights, then the weights and the forecast after training with the true previous target fed back (teacher forcing). The torch LSTM has two biases; the second is frozen at zero because NodeK keeps one."),
             ("Standardization, early stopping and save/load against a torch loop", "A two-layer network (`Outline`) trained with mean squared error and Adam from the same starting weights. DataFrame cases train with `standardize = true`; the reference standardizes with the column means and the population standard deviation. Split cases stop early on the validation loss (patience, minimum improvement, last or best weights). In every case a freshly built model loads the saved file and must predict exactly what the trained one did."),
             ("Action-value agent against a hand-written dueling double-Q step", "Dueling network, double-estimate target, target network copied every few updates, Huber or squared loss, Adam; both networks compared after training. "
              "Note that Ice holds out 10% of the rows for validation by default (`validation.split_ratio`); the comparison sets it to 0.")]
    for k, (title, text) in enumerate(extra):
        key = ["tft", "text", "forecaster", "outline", "agent"][k]  # argv[4:]: tft, text judge, forecaster, agent
        if len(sys.argv) > 4 + k:
            rows_x = json.loads(Path(sys.argv[4 + k]).read_text())
            out.append(f"### {title}\n")
            out.append(text + "\n")
            out.append(f"@@TABLE[{key}] Accuracy: {title}, largest difference\n")
            out.append("| case | largest difference | verdict |")
            out.append("|---|---|---|")
            for m in rows_x:
                d = max(x for x in (m["output"], m["stages"]) if x is not None)
                out.append(f"| {m['model']} | {fmt(d)} | {'agrees' if m['ok'] else '**differs** ' + m['note']} |")
            out.append("")
            out.append("")
    gpu_specs = []
    for spec in (sys.argv[11].split(",") if len(sys.argv) > 11 else []):  # device:outline.json:tft.json:gpu_name
        device, outline_json, tft_json, name = (spec.split(":") + [None] * 4)[:4]
        gpu_specs.append((device, {"mps": "Metal", "cuda": "CUDA"}[device], json.loads(Path(outline_json).read_text()),
                          json.loads(Path(tft_json).read_text()) if tft_json else None, name.replace("_", " ") if name else None))
    for device, label, rows_g, _, name in gpu_specs:
        gpu = f"the {label} GPU" + (f" ({name})" if name else "")
        out.append(f"### Standardization, early stopping and save/load, on {gpu}\n")
        out.append(f"The cases of @@REF[outline] with Ice training and predicting on {gpu}, against the same torch loop on the CPU. A GPU adds in "
                   "another order, so the tolerance is 5e-4 instead of 5e-5, and the reloaded model (built on the CPU) may differ from the trained one "
                   "by up to 1e-6; the number of epochs and the validation-loss sequence must still be the reference's.\n")
        out.append(f"@@TABLE[outline_{device}] Accuracy: standardization, early stopping and save/load on {gpu}, largest difference\n")
        out.append("| case | largest difference | verdict |")
        out.append("|---|---|---|")
        for m in rows_g:
            d = max(x for x in (m["output"], m["stages"]) if x is not None)
            out.append(f"| {m['model']} | {fmt(d)} | {'agrees' if m['ok'] else '**differs** ' + m['note']} |")
        out.append("")
    names = {d: (label, name) for d, label, _, _, name in gpu_specs}
    for spec in (sys.argv[12].split(",") if len(sys.argv) > 12 else []):  # device:images.json:text.json:forecaster.json:agent.json ("-" = not run)
        device, *files = spec.split(":")
        label, name = names[device]
        gpu = f"the {label} GPU" + (f" ({name})" if name else "")
        parts = [("images", "Image models (ResNet, ViT, U-Net)", "float32 on the GPU against the float64 torchvision / Pytorch-UNet reference on the CPU; the tolerance is 1e-3 of the largest value of the output, because float32 keeps its digits relative to the size of the activations, which random weights make large"),
                 ("text", "TextJudge", "the cases of @@REF[text], trained on the GPU, against the same torch loop on the CPU, tolerance 2e-4 instead of 2e-5"),
                 ("forecaster", "Autoregressive forecaster", "the cases of @@REF[forecaster], trained and forecasting on the GPU, tolerance 5e-4 instead of 5e-5"),
                 ("agent", "Action-value agent", "the cases of @@REF[agent], trained on the GPU, tolerance 5e-4 instead of 5e-5")]
        out.append(f"### Image, text, forecaster and agent models, on {gpu}\n")
        out.append(f"Every row runs Ice on {gpu} (the run is rejected unless the result lives there) and compares with the same reference as the CPU tables.\n")
        for (key, title, text), path in zip(parts, files):
            if path == "-":
                continue
            rows_g = json.loads(Path(path).read_text())
            if key == "images":
                rows_g = [m for m in rows_g]
            if key == "images" and device == "cuda":
                text += ". CUDA runs float32 convolutions in TF32 by default, as torch does; with that default the six ResNets differ by 5e-4 to 1.7e-3 (the ViTs and U-Nets stay within 1e-6), so this table is run with TF32 off (`PLUSS_CUDA_ALLOW_TF32=0`)"
            out.append(f"{title}: {text}.\n")
            out.append(f"@@TABLE[{key}_{device}] Accuracy: {title} on {gpu}, largest difference\n")
            out.append("| case | largest difference | verdict |")
            out.append("|---|---|---|")
            for m in rows_g:
                d = max(x for x in (m["output"], m["stages"]) if x is not None)
                out.append(f"| {m['model']} | {fmt(d)} | {'agrees' if m['ok'] else '**differs** ' + m['note']} |")
            out.append("")
    if len(sys.argv) > 10:
        tft_section(out, json.loads(Path(sys.argv[10]).read_text()))
    for device, label, _, runs_g, name in gpu_specs:
        if runs_g:
            tft_section(out, runs_g, label + (f", {name}" if name else ""), device)
    if len(sys.argv) > 9:
        bench = json.loads(Path(sys.argv[9]).read_text())
        out.append("## Performance\n")
        out.append("Tables in this part say how long Ice takes to train, not whether it is right. The numbers are on one machine on the day they were "
                   "taken (every library at its own default number of threads, TensorFlow's GPU hidden); the same model, data, batch size and "
                   "optimizer are used in all three, and the time is the whole training run (@@REF[perf]). Layer-level timings are in [SPEED_BENCHMARKS.md](SPEED_BENCHMARKS.md).\n")
        out.append("@@TABLE[perf] Performance: training time of a two-layer network, in seconds\n")
        out.append("| rows | features | width | batch | epochs | Ice (s) | torch loop (s) | Keras fit (s) | torch / Ice | Keras / Ice |")
        out.append("|---|---|---|---|---|---|---|---|---|---|")
        for r in bench:
            out.append(f"| {r['rows']} | {r['features']} | {r['width']} | {r['batch']} | {r['epochs']} | {r['ice_s']:.3f} | {r['torch_s']:.3f} | {r['keras_s']:.3f} | {r['torch_s'] / r['ice_s']:.2f} | {r['keras_s'] / r['ice_s']:.2f} |")
        out.append("\nA ratio above 1 means Ice took less time.\n")
    out.append("## Not covered yet\n")
    out.append("@@TABLE Coverage: what is not yet checked\n")
    out.append("| what | how it will be checked |")
    out.append("|---|---|")
    for spec in (sys.argv[12].split(",") if len(sys.argv) > 12 else []):
        device, *files = spec.split(":")
        missing = [n for n, f in zip(("image", "text", "forecaster", "agent"), files) if f == "-"]
        if missing:
            out.append(f"| {', '.join(missing).capitalize()} models on {names[device][0]} | not run yet |")
    for what, how in NOT_YET:
        out.append(f"| {what} | {how} |")
    out.append("")
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "parity"))
    from tables import number_tables
    text = "\n".join(out)
    where = [f"on {label}: the Outline cases in @@REF[outline_{d}]" + (f" and the transformer in @@REF[tftloss_{d}] and @@REF[tftshape_{d}]" if runs else "")
             for d, label, _, runs, _ in gpu_specs]
    for spec in (sys.argv[12].split(",") if len(sys.argv) > 12 else []):
        device, *files = spec.split(":")
        keys = [f"@@REF[{k}_{device}]" for k, f in zip(("images", "text", "forecaster", "agent"), files) if f != "-"]
        where = [w + ("; the image, text, forecaster and agent models in " + ", ".join(keys) if w.startswith(f"on {names[device][0]}") and keys else "") for w in where]
    text = text.replace("@@GPUREFS", (" With Ice on a GPU, " + "; ".join(where) + ".") if where else "")
    Path(sys.argv[3]).write_text(number_tables(text))


if __name__ == "__main__":
    main()

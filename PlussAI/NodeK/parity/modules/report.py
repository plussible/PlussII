#!/usr/bin/env python
"""Writes the NodeK parity report (Markdown) from the results module_parity.py saved with --json.

    python report.py results.json ../../../../Benchmarks/PlussAI/NODEK_PARITY.md [bench.json [spatial.json [device:modules.json:spatial.json,...]]]

Every number in the tables comes from the results file; the prose around them is in this file.
"""

import json
import sys
from collections import OrderedDict
from pathlib import Path

FAMILY_NOTES = {
    "optimizer": "Each case starts a vector and a matrix parameter from the same values and applies the same 12 gradients, handed to the optimizer "
                 "directly (so the update rule is tested without automatic differentiation). The numbers are the largest difference in the "
                 "parameters after any of the 12 steps. Gradient clipping in NodeK works on each parameter's gradient on its own (by value, or by "
                 "the norm of that gradient), the same as Keras' `clipnorm`; the torch reference clips each parameter separately to match, "
                 "because torch's own function clips by the norm of all gradients together. `Minimax` has no counterpart in either library and is "
                 "covered by its own tests; its `amsgrad` option was corrected with Adam's.",
    "recurrent": "Weights are drawn once and given to all three libraries (NodeK's `layer<i>.weight_ih` and so on map to torch's `weight_ih_l<layer>` "
                 "and `_reverse`, and to the Keras layer weights, reordering GRU gates where Keras orders them differently). `output` includes the final hidden "
                 "state, and for LSTM the final cell state.",
    "attention": "Multi-head attention with its masks, and the linear layer, against torch's `MultiheadAttention` and Keras' `MultiHeadAttention` "
                 "(the attention weights are compared as well as the output).",
    "transformer": "Encoder and decoder layers, stacks of them with and without the final norm, and the whole transformer, against torch's modules; "
                   "TensorFlow has no such layers, so its reference is composed from Keras attention, normalization and dense operations.",
}

INTRO = """# NodeK against torch and TensorFlow

NodeK is the layer of `pluss::ai::nn` that holds the modules, losses and optimizers every neural model in PlussAI is built
from (`pluss::ai::ice` trains them; `pluss::ai::insight`, `pluss::ai::sonic` and `pluss::ai::nlp` build on them). This report
asks one question over and over: **given the same inputs and the same parameters, does NodeK return the same output, the same
input gradients and the same parameter gradients as torch and TensorFlow?**

Companion reports: [lymph against classic](LYMPH_REPORT.md) (the same question one level up) and
[classic against scikit-learn](CLASSIC_VS_SKLEARN.md).

## How a case is checked

@@TABLE[method] Method: the five steps of one comparison

| step | what happens |
|---|---|
| 1. Inputs | A fixed-seed NumPy generator makes the inputs and, for modules that hold parameters, the parameter values. They are written to files, so all three libraries read the same numbers. |
| 2. NodeK | A small program ([`runner.cpp`](../../PlussAI/NodeK/parity/modules/runner.cpp)) builds the NodeK module with the case's options, loads the parameters, runs the forward pass, multiplies the output by a fixed random sensitivity, sums, and runs the backward pass. It writes the output, the gradient of every input and the gradient of every parameter. |
| 3. References | The same forward and backward pass is run in torch (autograd) and in TensorFlow (`GradientTape`) from the same files. Where a library has no such function, the case is run against the other library only, or against the formula written out (the case says so). |
| 4. Comparison | Output, input gradients and parameter gradients are compared element by element. The number reported is the largest `abs(a - b) / max(abs(b), 1)`. |
| 5. Verdict | A case agrees when that number is at most 1e-9 (float64) or 1e-4 (float32) against torch. TensorFlow evaluates a few functions (erf, softplus, tanh-based GELU) less precisely, so the tolerance against it is 3e-8 (float64) and 5e-4 (float32); the **torch ~ TF** column compares the two references with each other, so the reader can tell a reference's own noise from a NodeK difference. |

@@REF[method] describes one comparison. Each case runs in float64 and float32 on the CPU. The programs and the report generator are in
[`NodeK/parity/modules`](../../PlussAI/NodeK/parity/modules); the environment is `nlp_env` (torch {torch}, TensorFlow {tf}, NumPy {numpy}).

Reproduce:

```bash
tool/pluss build nodek_module_parity_runner --build-dir <a build folder>
python3 PlussAI/NodeK/parity/modules/module_parity.py <build folder>/bin/nodek_module_parity_runner --json results.json
python3 PlussAI/NodeK/parity/modules/report.py results.json Benchmarks/PlussAI/NODEK_PARITY.md
```
"""


def fmt(value):
    if value is None:
        return "n/a"
    if value == 0:
        return "0"
    if value != value:
        return "nan"
    return f"{value:.1e}"


def gradient_gap(r):
    if r is None:
        return "n/a"
    values = [v for v in (r.get("input_grad"), r.get("param_grad")) if v is not None]
    return fmt(max(values)) if values else "none"


def performance(bench):
    out = ["## Performance\n"]
    out.append("Tables in this part say how long a call takes, not whether it is right. The numbers are medians on one machine on the day they "
               "were taken (float32, CPU, every library at its own default number of threads, TensorFlow's GPU hidden); they are not a claim "
               "about any other machine. The full method, the Ice training timings and what was changed because of them are in "
               "[SPEED_BENCHMARKS.md](SPEED_BENCHMARKS.md). @@REF[perf] has the timings.\n")
    out.append("@@TABLE[perf] Performance: time of one forward and backward call, in milliseconds\n")
    out.append("| work | NodeK build (ms) | NodeK (ms) | torch (ms) | TensorFlow (ms) | torch / NodeK | TensorFlow / NodeK |")
    out.append("|---|---|---|---|---|---|---|")
    for r in bench["results"]:
        n, t, f = r["nodek_ms"], r["torch_ms"], r["tf_ms"]
        out.append(f"| {r['item']} | {r.get('nodek_build_ms', 0):.2f} | {n:.2f} | {t:.2f} | {f:.2f} | {t / n:.2f} | {f / n:.2f} |")
    out.append("")
    out.append("A ratio above 1 means NodeK took less time. *Build* is the time NodeK spends creating the layer and loading the given weights in "
               "each call; it is measured on the same call with the inputs cut to one row and is already subtracted from the NodeK column, "
               "because torch and TensorFlow are timed on tensors they already hold.\n")
    return "\n".join(out)


def spatial_names():
    return {k: v[0] for k, v in SPATIAL_NOTES.items()}


SPATIAL_NOTES = {
    "interpolate": ("`interpolate`", "nearest, nearest-exact, bilinear and bicubic resizing, with and without `align_corners` and `antialias`; up, down and mixed sizes; float32, float64 and uint8"),
    "pad": ("`pad`", "constant, reflect, replicate and circular padding, with positive and negative amounts"),
    "max_pool": ("max pooling", "kernels, strides, padding, dilation and ceil mode, with ties"),
    "avg_pool": ("average pooling", "padding counted or not in the divisor, ceil mode, an explicit divisor, and TensorFlow's SAME padding"),
    "adaptive_pool": ("adaptive pooling", "output sizes that do and do not divide the input"),
    "conv": ("`conv2d`, value and input gradient", "strides, padding, dilation, groups and SAME padding"),
    "conv_weight": ("`conv2d`, weight gradient", "the same settings"),
    "conv_bias": ("`conv2d`, bias gradient", "the same settings"),
    "transpose": ("`conv_transpose2d`, value and input gradient", "strides, padding, output padding, dilation and groups"),
    "transpose_weight": ("`conv_transpose2d`, weight gradient", "the same settings"),
    "group_norm": ("`group_norm`", "1, several and every channel as the group count, on 2-, 3- and 4-dimensional inputs"),
    "batch_norm": ("`batch_norm`, training", "batch statistics"),
    "batch_eval": ("`batch_norm`, evaluation", "stored running statistics"),
    "grid_sample": ("`grid_sample`", "bilinear and nearest sampling, zeros and border padding, `align_corners`"),
    "grid_points": ("`grid_sample`, gradient with respect to the sampling points", "bilinear sampling, zeros and border padding, `align_corners`"),
}


def spatial_section(data):
    notes = SPATIAL_NOTES
    out = ["### Spatial functions\n"]
    out.append("The functions that work on images are checked one case at a time against torch's: each case compares the value and the gradient "
               "with respect to every input, in the dtype it names, on the CPU. @@REF[spatial] counts agreeing cases, not differences; "
               "a case agrees at the tolerance of its dtype. The program is [`run_parity.py`](../../PlussAI/NodeK/parity/run_parity.py).\n")
    out.append("@@TABLE[spatial] Accuracy: spatial functions against torch, agreeing cases\n")
    out.append("| function | what the cases vary | cases | agree with torch |")
    out.append("|---|---|---|---|")
    total = [0, 0]
    for group, (agreed, count) in data["totals"].items():
        name, what = notes.get(group, (group, ""))
        out.append(f"| {name} | {what} | {count} | {agreed} / {count} |")
        total[0] += agreed
        total[1] += count
    out.append(f"\nIn all, {total[0]} of {total[1]} cases agree.\n")
    return "\n".join(out)


def gpu_section(device, label, results, spatial, spatial_full=None, gpu_name=None):
    """The same comparisons run with NodeK on a GPU (the references stay on the CPU), float32 only."""
    out = [f"### {label}\n"]
    out.append(f"The module, loss and optimizer cases of the tables above are run again with NodeK's modules, inputs and parameters on the "
               f"{label} GPU ({device}{', ' + gpu_name if gpu_name else ''}) and compared with the same torch results computed on the CPU. {'Metal has no 64-bit floating point, so only the float32 cases are run. ' if device == 'mps' else 'Both the float32 and the float64 cases are run. '}"
               f"The runner records the device each result was computed on and a case that ran anywhere else does not count. The same tolerance "
               f"as on the CPU is used (1e-4 relative for float32), which a GPU meets because the sums it forms differ from the CPU's only in "
               f"the last few digits. @@REF[gpu_{device}] counts the cases and @@REF[gpu_{device}_spatial] the image functions.\n")
    out.append(f"@@TABLE[gpu_{device}] Accuracy: NodeK on {label} against torch on the CPU, by family\n")
    out.append("| family | comparisons | agree with torch | worst difference |")
    out.append("|---|---|---|---|")
    families = OrderedDict()
    for r in results:
        if r["library"] == "torch":
            families.setdefault(r["family"], []).append(r)
    total = [0, 0]
    for family, rows in families.items():
        ok = sum(r["ok"] for r in rows)
        gaps = [v for r in rows for v in (r["forward"], r["input_grad"], r["param_grad"]) if v is not None]
        out.append(f"| {family} | {len(rows)} | {ok} / {len(rows)} | {fmt(max(gaps) if gaps else None)} |")
        total[0] += ok
        total[1] += len(rows)
    out.append(f"\nIn all, {total[0]} of {total[1]} comparisons agree.\n")
    if spatial is not None:
        out.append(f"@@TABLE[gpu_{device}_spatial] Accuracy: spatial functions on {label} against torch on the CPU, agreeing cases\n")
        full = spatial_full is not None
        out.append("| function | cases | agree with torch | agree with torch, TF32 off |" if full else "| function | cases | agree with torch |")
        out.append("|---|---|---|---|" if full else "|---|---|---|")
        names = spatial_names()
        t = [0, 0, 0]
        for group, (agreed, count) in spatial["totals"].items():
            extra = ""
            if full:
                a2 = spatial_full["totals"][group][0]
                extra = f" {a2} / {count} |"
                t[2] += a2
            out.append(f"| {names.get(group, group)} | {count} | {agreed} / {count} |{extra}")
            t[0] += agreed
            t[1] += count
        tail = (f" With TF32 matrix arithmetic switched off (`PLUSS_CUDA_ALLOW_TF32=0`) {t[2]} of {t[1]} agree: the float32 convolutions "
                "run on tensor cores in TF32 by default, as torch's do, which keeps about 10 bits of each product and shows as a relative "
                "difference of 1e-3 in the weight gradient of a convolution that sums 7840 terms.") if full else ""
        out.append(f"\nIn all, {t[0]} of {t[1]} cases agree.{tail} The float64 cases are left out because Metal has no 64-bit floating point.\n")
    return "\n".join(out)


def build(results, findings, versions, bench=None, spatial=None, gpus=()):
    out = [INTRO.format(**versions)]
    families = OrderedDict()
    for r in results:
        families.setdefault(r["family"], []).append(r)

    out.append("## Accuracy\n")
    out.append("Tables in this part say whether NodeK returns the same numbers as torch and TensorFlow. @@REF[summary] counts the comparisons for each family, @@REF[fixed] lists what the comparison found and fixed, the family tables after them (from @@REF[activation] to @@REF[optimizer]) give the numbers case by case, @@REF[spatial] counts the image functions, and the GPU part after them repeats the comparisons with NodeK on a GPU.\n")
    out.append("### Summary\n")
    out.append("@@TABLE[summary] Accuracy: agreement with torch and TensorFlow, by family\n")
    out.append("| family | comparisons | agree with torch | agree with TensorFlow | differ from TensorFlow by convention | torch ~ TF agree | worst difference vs torch |")
    out.append("|---|---|---|---|---|---|---|")
    total = [0, 0]
    for family, rows in families.items():
        def count(lib):
            sel = [r for r in rows if r["library"] == lib]
            return sum(r["ok"] for r in sel), len(sel)
        t, f, x = count("torch"), count("tf"), count("torch~tf")
        gaps = [v for r in rows if r["library"] == "torch" for v in (r["forward"], r["input_grad"], r["param_grad"]) if v is not None]
        conv = sum(1 for r in rows if r["library"] == "tf" and r.get("convention"))
        out.append(f"| {family} | {t[1]} | {t[0]} / {t[1]} | {f[0]} / {f[1]} | {conv} | {x[0]} / {x[1]} | {fmt(max(gaps) if gaps else None)} |")
        total[0] += t[0]
        total[1] += t[1]
    out.append(f"\nIn all, NodeK agrees with torch in **{total[0]} of {total[1]}** comparisons. A comparison is one case in one dtype, "
               "checking the output and every gradient.\n")

    if findings:
        out.append("### Differences found and fixed\n")
        out.append("@@TABLE[fixed] Accuracy: differences found and fixed\n")
        out.append("| # | where | what differed | resolution |")
        out.append("|---|---|---|---|")
        for i, (where, what, fix) in enumerate(findings, 1):
            out.append(f"| {i} | {where} | {what} | {fix} |")
        out.append("")

    for family, rows in families.items():
        out.append(f"### {family.capitalize()}\n")
        if family in FAMILY_NOTES:
            out.append(FAMILY_NOTES[family] + "\n")
        out.append("Largest relative difference, per case and dtype. The gradient columns are the larger of the input-gradient and "
                   "parameter-gradient differences; `n/a` means the library has no such function, `none` that the case has no gradient to compare.\n")
        out.append(f"@@TABLE[{family}] Accuracy: {family}, largest relative difference per case and dtype\n")
        out.append("| case | dtype | torch: output | torch: gradients | TensorFlow: output | TensorFlow: gradients | torch ~ TF | verdict |")
        out.append("|---|---|---|---|---|---|---|---|")
        by_case = OrderedDict()
        for r in rows:
            by_case.setdefault((r["name"], r["dtype"]), {})[r["library"]] = r
        for (name, dtype), libs in by_case.items():
            t, f, x = libs.get("torch"), libs.get("tf"), libs.get("torch~tf")
            verdict = "no reference" if t is None else ("agrees" if t["ok"] else "DIFFERS")
            mark = "(convention) " if f is not None and f.get("convention") else ("(!) " if f is not None and not f["ok"] else "")
            xx = "n/a" if x is None else ("agree" if x["ok"] else "differ")
            out.append(f"| {name} | {dtype} | {fmt(t['forward']) if t else 'n/a'} | {gradient_gap(t)} | "
                       f"{mark}{fmt(f['forward']) if f else 'n/a'} | {gradient_gap(f)} | {xx} | {verdict} |")
        notes = OrderedDict()
        for r in rows:
            if r.get("convention"):
                notes[r["name"]] = r["convention"]
        for name, text in notes.items():
            out.append(f"*{name}, TensorFlow:* {text}.\n")
        out.append("")
    if spatial is not None:
        out.append(spatial_section(spatial))
    for device, label, res, sp, full, name in gpus:
        out.append(gpu_section(device, label, res, sp, full, name))
    if bench is not None:
        out.append(performance(bench))
    return "\n".join(out)


if __name__ == "__main__":
    import numpy
    import tensorflow
    import torch
    results = json.loads(Path(sys.argv[1]).read_text())
    sys.path.insert(0, str(Path(__file__).parent))
    from findings import FINDINGS
    versions = {"torch": torch.__version__.split("+")[0], "tf": tensorflow.__version__, "numpy": numpy.__version__}
    bench = json.loads(Path(sys.argv[3]).read_text()) if len(sys.argv) > 3 else None
    spatial = json.loads(Path(sys.argv[4]).read_text()) if len(sys.argv) > 4 else None
    labels = {"mps": "Metal (MPS)", "cuda": "CUDA"}
    gpus = []
    for spec in (sys.argv[5].split(",") if len(sys.argv) > 5 else []):  # device:modules.json:spatial.json
        device, modules, image, full, name = (spec.split(":") + [None] * 5)[:5]
        gpus.append((device, labels[device], json.loads(Path(modules).read_text()), json.loads(Path(image).read_text()) if image else None,
                     json.loads(Path(full).read_text()) if full else None, name.replace("_", " ") if name else None))
    sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "parity"))
    from tables import number_tables
    Path(sys.argv[2]).write_text(number_tables(build(results, FINDINGS, versions, bench, spatial, gpus)))

"""Analyze one policy's Pluss JSONL runs. See SERIES_CPU_BENCHMARKING.md."""
import argparse
import json
import math
import os
import platform
import statistics
import time
from contextlib import ExitStack
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("folder", type=Path)
p.add_argument("policy", choices=["serial", "default"])
p.add_argument("out", type=Path)
p.add_argument("--revision", required=True)
p.add_argument("--sdk", help="label of the optional previous SDK")
p.add_argument("--runs", type=int, default=3)
args = p.parse_args()
controls = ["PLUSS_NUM_THREADS", "VECLIB_MAXIMUM_THREADS", "OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS",
            "OPENBLAS_DEFAULT_NUM_THREADS", "MKL_NUM_THREADS", "BLIS_NUM_THREADS"]
if args.policy == "serial":
    os.environ.update(dict.fromkeys(controls, "1"))

import numpy as np
import torch

if args.policy == "serial":
    torch.set_num_threads(1)
elif os.environ.get("PLUSS_NUM_THREADS", "0").isdigit() and int(os.environ.get("PLUSS_NUM_THREADS", "0")):
    torch.set_num_threads(int(os.environ["PLUSS_NUM_THREADS"]))


def tensor(m, n, seed, dtype):
    i = np.arange(m*n, dtype=np.int64)
    return (((i * 73 + seed * 19) % 251 - 125) / 64).astype(dtype).reshape(m, n)


def functions(row, dtype, use_torch=False):
    op, m, n, k = (row[key] for key in ("op", "m", "n", "k"))
    a = tensor(m, k or n, 1, dtype)
    b = tensor(k or (1 if op in ("broadcast", "gt_row", "where_row") else m), n, 2, dtype)
    if op == "div":
        b += 3
    if op in ("log", "sqrt"):
        a += 2
    if op == "offset":
        a.fill(1e8 if row["bits"] == 32 else 1e16)
    if use_torch:
        a, b = torch.from_numpy(a), torch.from_numpy(b)

    mask = b > 0 if op == "where_row" else None

    def rows():
        mx = a.max(axis=1, keepdims=True)
        z = a - mx
        exp = np.exp(z)
        s = exp.sum(axis=1, keepdims=True)
        if op == "logsumexp":
            return (mx + np.log(s)).ravel()
        if op == "log_softmax":
            return z - np.log(s)
        return exp / s

    view = a.T
    return {
        "mm": lambda: a @ b, "blas": lambda: a @ b,
        "add": lambda: a + b, "broadcast": lambda: a + b, "mul": lambda: a * b,
        "sigmoid": lambda: a.sigmoid() if use_torch else 1/(1+np.exp(-a)),
        "gelu_tanh": lambda: torch.nn.functional.gelu(a, approximate="tanh") if use_torch else
            .5*a*(1+np.tanh(np.sqrt(2/np.pi).item()*(a+.044715*a*a*a))),
        "layer_norm": lambda: torch.nn.functional.layer_norm(a,(n,)) if use_torch else
            (a-a.mean(axis=1,keepdims=True))/np.sqrt(a.var(axis=1,keepdims=True)+1e-5),
        "relu": lambda: a.relu() if use_torch else np.maximum(a, 0),
        "sub": lambda: a-b, "div": lambda: a/b, "gt_row": lambda: a>b,
        "scalar_add": lambda: a+2.0,
        "where_row": lambda: torch.where(mask,a,b) if use_torch else np.where(mask,a,b),
        "mean": lambda: a.mean(),
        "var": lambda: a.var() if use_torch else a.var(ddof=1),
        "amax": lambda: a.max(), "amin": lambda: a.min(),
        "row_std": lambda: a.std(1) if use_torch else a.std(1,ddof=1),
        "transpose_mean": lambda: view.mean(1),
        "sum": lambda: a.sum(), "std": lambda: a.std() if use_torch else a.std(ddof=1),
        "row_sum": lambda: a.sum(1), "transpose_sum": lambda: view.sum(1),
        "exp": lambda: a.exp() if use_torch else np.exp(a),
        "log": lambda: a.log() if use_torch else np.log(a),
        "sqrt": lambda: a.sqrt() if use_torch else np.sqrt(a),
        "cos": lambda: a.cos() if use_torch else np.cos(a),
        "tanh": lambda: a.tanh() if use_torch else np.tanh(a),
        "sin": lambda: a.sin() if use_torch else np.sin(a),
        "softmax": lambda: a.softmax(1) if use_torch else rows(),
        "offset": lambda: a.softmax(1) if use_torch else rows(),
        "log_softmax": lambda: a.log_softmax(1) if use_torch else rows(),
        "logsumexp": lambda: a.logsumexp(1) if use_torch else rows(),
    }[op]


def timed(fn, reps):
    samples = []
    for i in range(-3, reps):
        start = time.perf_counter_ns()
        output = fn()
        dt = time.perf_counter_ns() - start
        if i >= 0:
            samples.append(dt / 1000)
        del output
    samples.sort()
    return [statistics.median(samples), samples[math.ceil(.95*reps)-1]]


def key(row):
    return tuple(row[k] for k in ("op", "bits", "m", "n", "k"))


def load(name):
    trials = []
    for i in range(1, args.runs + 1):
        path = args.folder / f"{args.policy}-{name}-{i}.log"
        data = [json.loads(line) for line in path.read_text().splitlines() if line.startswith("{")]
        meta = {k: v for d in data if "op" not in d for k, v in d.items()}
        cases = {key(d): d for d in data if "op" in d}
        complete = any(k[0] == "mm" and k[1] == 64 for k in cases)
        if meta.get("non_matrix_complete"):
            complete = all(any(k[0] == "offset" and k[1] == bits for k in cases) for bits in (32,64))
        if not complete or meta.get("msharp") != args.policy or not cases or len(cases) != sum("op" in d for d in data):
            raise ValueError(f"Incomplete or duplicate runs in {path}")
        if trials and (list(trials[0][1]) != list(cases) or meta["provider"] != trials[0][0]["provider"]):
            raise ValueError(f"Coverage or provider changed in {path}")
        trials.append((meta, cases))
    return trials


libraries = ["current", "sdk"] if args.sdk else ["current"]
runs = {name: load(name) for name in libraries}
cases = runs["current"][0][1]
report = dict(policy=args.policy, revision=args.revision, sdk=args.sdk, platform=platform.platform(),
              architecture=platform.machine(), numpy=np.__version__, torch=str(torch.__version__),
              torch_threads=torch.get_num_threads(), torch_build=torch.__config__.show(),
              environment={k: os.environ.get(k) for k in controls},
              processes={name: [r[0] for r in trials] for name, trials in runs.items()},
              timing="microseconds [median, p95] per trial", cases=[])
try:
    from threadpoolctl import threadpool_info
    report["pools"] = [{k: d.get(k) for k in ("internal_api", "version", "num_threads", "architecture")}
                       for d in threadpool_info()]
except ImportError:
    pass


def validate(out, ref, bits):
    flat = np.asarray(out, dtype=np.float64).ravel()
    if flat.size != ref.size:
        raise ValueError("Wrong output size")
    rtol, atol = (3e-5, 2e-6) if bits == 32 else (1e-11, 1e-12)
    return dict(max_abs=float(np.max(np.abs(flat-ref))),
                passed=bool(np.allclose(flat, ref, rtol=rtol, atol=atol)))


failures = []
with ExitStack() as stack:
    files = {name: stack.enter_context((args.folder / f"{args.policy}-{name}-1.bin").open("rb"))
             for name in libraries}
    # A previous build can have a different BLAS provider. Follow its own output order.
    positions = {}
    for name, trials in runs.items():
        pos = 0
        for ident, row in trials[0][1].items():
            positions[name, ident] = pos
            pos += row["count"] * (row["bits"] // 8)
        if files[name].seek(0, 2) != pos:
            raise ValueError(f"Unexpected validation file size for {name}")
    for ident, row in cases.items():
        bits = row["bits"]
        dtype = np.float32 if bits == 32 else np.float64
        ref = np.asarray(functions(row, np.float64)()).ravel()
        record = {k: v for k, v in row.items() if k not in ("median_us", "p95_us")}
        times, errors = {}, {}
        for name, trials in runs.items():
            if (name, ident) not in positions:
                if row["op"] == "blas":
                    continue
                raise ValueError(f"Missing {ident} for {name}")
            files[name].seek(positions[name, ident])
            count = trials[0][1][ident]["count"]
            errors[name] = validate(np.fromfile(files[name], dtype, count), ref, bits)
            times[name] = [[t[ident]["median_us"], t[ident]["p95_us"]] for _, t in trials]
        if row["op"] != "blas":
            for name in ("numpy", "torch"):
                fn = functions(row, dtype, name == "torch")
                errors[name] = validate(fn(), ref, bits)
                times[name] = [timed(fn, row["reps"]) for _ in range(args.runs)]
        for name, error in errors.items():
            if not error["passed"]:
                failures.append((name, ident, error["max_abs"]))
        record.update(times=times, errors=errors)
        report["cases"].append(record)

report["failures"] = failures
args.out.write_text(json.dumps(report, allow_nan=False, separators=(",", ":")) + "\n")
print(len(cases), "cases", failures)
if any(name != "sdk" for name, _, _ in failures):
    raise SystemExit(1)

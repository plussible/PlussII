#!/usr/bin/env python3
"""Series vs torch vs numpy. Run from the cpp_env python:

    series_bench.py <path to series_bench executable> [--quick] [--json out.json]

Times numpy and torch on the workloads in series_bench.cpp (float32, median of repeated calls after warm-up), runs the
Series executable, and prints a markdown table of milliseconds with the ratio Series / torch (below 1 means Series is
faster). Thread counts are left at each library's default and are printed with the environment.
"""
import json, platform, subprocess, sys, time
import numpy as np
import torch

quick = "--quick" in sys.argv
args = [a for a in sys.argv[1:] if not a.startswith("--")]
exe = args[0]
out_json = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None


def median_ms(reps, fn):
    fn(); fn()
    t = []
    for _ in range(reps):
        t0 = time.perf_counter(); fn(); t.append((time.perf_counter() - t0) * 1e3)
    t.sort()
    return t[len(t) // 2]


def reps_for(n):
    return 5 if quick else (200 if n <= 100000 else 20)


rows = {}  # (op, n) -> {lib: ms}


def rec(lib, op, n, ms):
    rows.setdefault((op, n), {})[lib] = ms


sizes = [1000, 1000000] if quick else [1000, 100000, 10000000]
rng = np.random.default_rng(1)
for n in sizes:
    r = reps_for(n)
    a = rng.standard_normal(n).astype(np.float32); b = rng.standard_normal(n).astype(np.float32)
    ta, tb = torch.from_numpy(a.copy()), torch.from_numpy(b.copy())
    cond, tcond = a > 0, ta > 0
    np_ops = {
        "add": lambda: a + b, "mul": lambda: a * b, "exp": lambda: np.exp(a), "sin": lambda: np.sin(a),
        "relu": lambda: np.maximum(a, 0), "where": lambda: np.where(cond, a, b), "sum": lambda: a.sum(),
        "mean": lambda: a.mean(), "std": lambda: a.std(ddof=1), "cumsum": lambda: np.cumsum(a),
        "cumprod": lambda: np.cumprod(a), "sort": lambda: np.sort(a), "argsort": lambda: np.argsort(a),
    }
    t_ops = {
        "add": lambda: ta + tb, "mul": lambda: ta * tb, "exp": lambda: ta.exp(), "sin": lambda: ta.sin(),
        "relu": lambda: ta.relu(), "where": lambda: torch.where(tcond, ta, tb), "sum": lambda: ta.sum(),
        "mean": lambda: ta.mean(), "std": lambda: ta.std(), "cumsum": lambda: ta.cumsum(0),
        "cumprod": lambda: ta.cumprod(0), "sort": lambda: ta.sort().values, "argsort": lambda: ta.argsort(),
    }
    for op in np_ops:
        rr = (3 if quick else (50 if n <= 100000 else 5)) if op in ("sort", "argsort") else r
        rec("numpy", op, n, median_ms(rr, np_ops[op]))
        rec("torch", op, n, median_ms(rr, t_ops[op]))

m = rng.standard_normal((1000, 1000)).astype(np.float32); tm = torch.from_numpy(m.copy())
r = 5 if quick else 50
def np_softmax():
    e = np.exp(m - m.max(1, keepdims=True)); return e / e.sum(1, keepdims=True)
def np_lse():
    mx = m.max(1, keepdims=True); return (mx[:, 0] + np.log(np.exp(m - mx).sum(1)))
for lib, f in (("numpy", {"sum_dim1": lambda: m.sum(1), "softmax_dim1": np_softmax, "logsumexp_dim1": np_lse}),
               ("torch", {"sum_dim1": lambda: tm.sum(1), "softmax_dim1": lambda: tm.softmax(1),
                          "logsumexp_dim1": lambda: tm.logsumexp(1)})):
    for op, fn in f.items():
        rec(lib, op, 1000000, median_ms(r, fn))

for n in ([128, 512] if quick else [64, 256, 1024]):
    x = rng.standard_normal((n, n)).astype(np.float32); y = rng.standard_normal((n, n)).astype(np.float32)
    tx, ty = torch.from_numpy(x.copy()), torch.from_numpy(y.copy())
    rr = 3 if quick else (100 if n <= 256 else 10)
    rec("numpy", "matmul", n, median_ms(rr, lambda: x @ y)); rec("torch", "matmul", n, median_ms(rr, lambda: tx @ ty))
for n in ([1024] if quick else [1024, 65536, 1048576]):
    x = rng.standard_normal(n).astype(np.float32); tx = torch.from_numpy(x.copy())
    rr = 3 if quick else (100 if n <= 65536 else 10)
    rec("numpy", "fft", n, median_ms(rr, lambda: np.abs(np.fft.fft(x)))); rec("torch", "fft", n, median_ms(rr, lambda: torch.fft.fft(tx).abs()))
    rec("numpy", "rfft", n, median_ms(rr, lambda: np.abs(np.fft.rfft(x)))); rec("torch", "rfft", n, median_ms(rr, lambda: torch.fft.rfft(tx).abs()))

cmd = [exe] + (["--quick"] if quick else [])
for line in subprocess.run(cmd, capture_output=True, text=True, check=True).stdout.splitlines():
    d = json.loads(line); rec("pluss", d["op"], d["n"], d["ms"])

print(f"machine: {platform.platform()} {platform.processor()}; numpy {np.__version__}, torch {torch.__version__}; "
      f"torch threads {torch.get_num_threads()}; quick={quick}")
print("| op | n | numpy ms | torch ms | Series ms | Series / torch | Series / numpy |\n|---|---:|---:|---:|---:|---:|---:|")
for (op, n), v in rows.items():
    print(f"| {op} | {n} | {v['numpy']:.4g} | {v['torch']:.4g} | {v['pluss']:.4g} | {v['pluss']/v['torch']:.2f} | {v['pluss']/v['numpy']:.2f} |")
if out_json:
    json.dump([{"op": o, "n": n, **v} for (o, n), v in rows.items()], open(out_json, "w"), indent=1)

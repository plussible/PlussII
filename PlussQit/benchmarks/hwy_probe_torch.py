"""Times torch on the operations hwy_probe.cpp times, with the same sizes, data shape and median rule.
Prints one JSON object per line: {"lib":"torch","op":...,"dtype":...,"n":...,"ms":...}. The first line names the thread count."""
import json
import statistics
import sys
import time

import torch

quick = "--quick" in sys.argv
print(json.dumps({"info": "torch", "version": torch.__version__, "threads": torch.get_num_threads()}), flush=True)


def median_ms(reps, fn):
    fn()
    fn()
    t = []
    for _ in range(reps):
        t0 = time.perf_counter()
        fn()
        t.append((time.perf_counter() - t0) * 1e3)
    return statistics.median(t)


for n in ([100000, 1000000] if quick else [100000, 1000000, 10000000]):
    reps = 5 if quick else (200 if n <= 100000 else 20)
    for name, dt in (("float32", torch.float32), ("float64", torch.float64)):
        g = torch.Generator().manual_seed(1)
        a = torch.randn(n, generator=g, dtype=dt)
        b = torch.randn(n, generator=g, dtype=dt)
        out = torch.empty_like(a)
        ops = {
            "add": lambda: torch.add(a, b, out=out),
            "exp": lambda: torch.exp(a, out=out),
            "sin": lambda: torch.sin(a, out=out),
        }
        if dt == torch.float32:
            ops["relu"] = lambda: torch.clamp_min(a, 0.0, out=out)
        for op, fn in ops.items():
            print(json.dumps({"lib": "torch", "op": op, "dtype": name, "n": n, "ms": round(median_ms(reps, fn), 6), "reps": reps}), flush=True)

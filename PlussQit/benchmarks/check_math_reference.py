"""Check the non-matrix suite against 85-digit arithmetic, including all tails."""
import csv
from decimal import Decimal as D, getcontext
from functools import lru_cache
from pathlib import Path
import sys

import numpy as np
from compare_series_hosts import cases

getcontext().prec = 85
OPS = ("exp", "log", "sin", "cos", "tanh", "sqrt")


def reference(op, x):
    if op == "exp":
        return x.exp()
    if op == "sqrt":
        return (x+2).sqrt()
    if op == "log":
        return (x+2).ln()
    if op == "tanh":
        r = (2*x).exp()
        return (r-1)/(r+1)
    # The benchmark inputs are in [-2,2]. Sum until the last retained digit settles.
    k = int(op == "sin")
    total = term = x if k else D(1)
    while True:
        k += 2
        term *= -x*x / (k*(k-1))
        new = total + term
        if new == total:
            return total
        total = new


@lru_cache(None)
def cycle(op, bits):
    return np.array([float(reference(op, D((i*73+19)%251-125)/64)) for i in range(251)],
                    dtype=f"<f{bits//8}")


def check(folder, output):
    failures = []
    with output.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["policy","bits","op","n","max_ulp","exact","total"])
        for mode in ("default", "serial"):
            seen = set()
            for (op,bits,m,n,k), data in cases(folder, mode).items():
                if op not in OPS:
                    continue
                expected = np.resize(cycle(op,bits), data.shape)
                if not np.isfinite(data).all() or np.any(np.signbit(expected) != np.signbit(data)):
                    raise ValueError((mode, bits, op, n, "invalid sign or nonfinite"))
                integer = f"<i{bits//8}"
                delta = np.abs(expected.view(integer)-data.view(integer))
                writer.writerow([mode,bits,op,n,int(delta.max()),np.count_nonzero(delta==0),data.size])
                if delta.max() > (1 if bits == 32 or op == "sqrt" else 4):
                    failures.append((mode, bits, op, n, int(delta.max())))
                seen.add((op,bits,n))
            if seen != {(op,b,n) for op in OPS for b in (32,64) for n in (1024,100000,1048576)}:
                raise ValueError("Incomplete math coverage")


    if failures:
        raise ValueError(failures)

if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))

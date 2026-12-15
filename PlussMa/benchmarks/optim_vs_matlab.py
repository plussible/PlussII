#!/usr/bin/env python3
"""Merge MATLAB timings with the pluss and scipy results of optim_vs_scipy.py and flag objective differences.

    optim_vs_matlab.py <json from optim_vs_scipy.py --json> <matlab jsonl from optim_vs_matlab.m> [--tol 1e-6]

Prints milliseconds, the objective each solver reached, and a flag column: "differs" when a solver's objective is further
from pluss's than tol (relative, with an absolute floor of 1e-7), and which side is lower (all problems are minimisations).
Convergence-sensitive cases (a local minimum, an iteration cap) are named in the report text.
"""
import json, sys
rows = json.load(open(sys.argv[1]))
tol = float(sys.argv[sys.argv.index("--tol") + 1]) if "--tol" in sys.argv else 1e-6
for line in open(sys.argv[2]):
    d = json.loads(line)
    rows.setdefault(d["case"], {})[d["lib"]] = dict(ms=d["ms"], objective=d["objective"], iterations=d["iterations"], ok=bool(d["ok"]))
if "--garch" in sys.argv:  # output of plussma_optima_clone_parity_bench: the GARCH(1,1) rows of the Optima solvers
    for line in open(sys.argv[sys.argv.index("--garch") + 1]):
        c = [x.strip() for x in line.split("|")]
        if len(c) > 15 and c[1] == "Garch11" and c[3] in ("SequentialQP", "InternalProtocol"):
            rows.setdefault(f"garch11_{c[2]}", {})[f"pluss {c[3]}"] = dict(ms=float(c[15]), objective=float(c[9]), iterations=float(c[7]), ok=c[5] == "Converged")
print("| case | solver | ms | objective | converged | vs pluss objective |\n|---|---|---:|---:|---|---|")
for case, libs in rows.items():
    ref = libs.get("pluss") or libs.get("pluss SequentialQP")
    for lib, v in sorted(libs.items(), key=lambda kv: (not kv[0].startswith("pluss"), kv[0])):
        flag = ""
        if ref and not lib.startswith("pluss"):
            diff = v["objective"] - ref["objective"]
            if abs(diff) > tol * max(1.0, abs(ref["objective"])) + 1e-7:
                flag = "differs: " + ("solver lower" if diff < 0 else "pluss lower")
            else:
                flag = "same"
        print(f"| {case} | {lib} | {v['ms']:.4g} | {v['objective']:.8g} | {'yes' if v['ok'] else 'no'} | {flag} |")

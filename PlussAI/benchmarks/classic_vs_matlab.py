#!/usr/bin/env python3
"""classic against MATLAB (and scikit-learn): merges a classic_vs_sklearn.py --json file with MATLAB timings and scores.

    classic_vs_matlab.py <json from classic_vs_sklearn.py --json> <work dir used for that run> [--matlab PATH] [--tol 0.01]

Runs classic_vs_matlab.m headless on the same data files, then prints fit ms, predict ms and the quality score for pluss,
scikit-learn and MATLAB, with a flag when the pluss score is further from MATLAB's than tol (relative).
"""
import json, os, subprocess, sys, tempfile
args = [a for a in sys.argv[1:] if not a.startswith("--")]
opt = lambda n, d=None: sys.argv[sys.argv.index(n) + 1] if n in sys.argv else d
matlab = opt("--matlab", "/Applications/MATLAB_R2025b.app/bin/matlab"); tol = float(opt("--tol", "0.01"))
res = json.load(open(args[0])); work = args[1]
here = os.path.dirname(os.path.abspath(__file__)); out = os.path.join(tempfile.mkdtemp(), "m.jsonl")
subprocess.run([matlab, "-batch", f"addpath('{here}'); classic_vs_matlab('{work}','{out}')"], check=True, stdout=subprocess.DEVNULL)
for line in open(out):
    d = json.loads(line); res.setdefault(d["case"], {})["matlab"] = dict(fit=d["fit_ms"], predict=d["predict_ms"], score=d["score"], sname=d["measure"])
print("| case | library | fit ms | predict ms | quality | measure | vs MATLAB quality |\n|---|---|---:|---:|---:|---|---|")
for case, libs in res.items():
    ref = libs.get("matlab")
    for lib, v in sorted(libs.items(), key=lambda kv: (kv[0] != "pluss", kv[0])):
        flag = ""
        if ref and lib == "pluss" and "diff" not in v["sname"] and ref["sname"] == v["sname"]:
            rel = abs(v["score"] - ref["score"]) / max(abs(ref["score"]), 1e-12)
            flag = "differs" if rel > tol else "same"
        print(f"| {case} | {'pluss classic' if lib == 'pluss' else lib} | {v['fit']:.4g} | {v['predict']:.4g} | {v['score']:.5g} | {v['sname']} | {flag} |")

#!/usr/bin/env python3
"""Series against MATLAB (and torch, numpy): merges a series_bench.py --json file with MATLAB timings.

    series_vs_matlab.py <series.json from series_bench.py> [--matlab /Applications/MATLAB_R2025b.app/bin/matlab]

Runs series_vs_matlab.m headless, then prints one table: milliseconds for numpy, torch, MATLAB and Series, and Series / MATLAB.
"""
import json, os, subprocess, sys, tempfile
args = [a for a in sys.argv[1:] if not a.startswith("--")]
matlab = sys.argv[sys.argv.index("--matlab") + 1] if "--matlab" in sys.argv else "/Applications/MATLAB_R2025b.app/bin/matlab"
rows = {(r["op"], r["n"]): r for r in json.load(open(args[0]))}
here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(tempfile.mkdtemp(), "m.jsonl")
subprocess.run([matlab, "-batch", f"addpath('{here}'); series_vs_matlab('{out}')"], check=True)
for line in open(out):
    d = json.loads(line); rows.setdefault((d["op"], d["n"]), {})["matlab"] = d["ms"]
print("| op | n | numpy ms | torch ms | MATLAB ms | Series ms | Series / MATLAB | Series / torch |\n|---|---:|---:|---:|---:|---:|---:|---:|")
for (op, n), v in rows.items():
    m = v.get("matlab")
    print(f"| {op} | {n} | {v['numpy']:.4g} | {v['torch']:.4g} | {('%.4g' % m) if m else 'n/a'} | {v['pluss']:.4g} | {('%.2f' % (v['pluss']/m)) if m else 'n/a'} | {v['pluss']/v['torch']:.2f} |")

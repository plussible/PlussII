"""Reads the JSON lines that hwy_probe and hwy_probe_torch.py wrote (any number of runs) and prints, per operation,
the median over runs of each library and the ratios that matter. Usage: hwy_probe_summary.py <file>..."""
import json
import statistics
import sys
from collections import defaultdict

cell = defaultdict(list)
info = []
for path in sys.argv[1:]:
    for line in open(path):
        line = line.strip()
        if not line.startswith("{"):
            continue
        r = json.loads(line)
        if "info" in r:
            if r not in info:
                info.append(r)
            continue
        cell[(r["op"], r["dtype"], r["n"], r["lib"])].append(r["ms"])

for r in info:
    print(json.dumps(r))
med = {k: statistics.median(v) for k, v in cell.items()}
print()
print("ms (median of runs).  plain/hwy: one thread.  *_mt: split over all cores.  torch: its own threads.")
print(f"{'op':5} {'dtype':8} {'n':>9} {'plain':>9} {'hwy':>9} {'plain_mt':>9} {'hwy_mt':>9} {'torch':>9} | {'hwy x':>6} {'hwy_mt x':>8} {'hwy_mt/torch':>12} {'plain_mt/torch':>14}")
keys = sorted({(k[0], k[1], k[2]) for k in med}, key=lambda k: (k[1], k[0], k[2]))
for op, dt, n in keys:
    g = lambda lib: med.get((op, dt, n, lib))
    f = lambda v: f"{v:9.4f}" if v is not None else f"{'':>9}"
    ratio = lambda a, b, w: f"{a / b:{w}.2f}" if (a is not None and b) else " " * w
    p, h, pm, hm, t = g("plain"), g("hwy"), g("plain_mt"), g("hwy_mt"), g("torch")
    print(f"{op:5} {dt:8} {n:9d} {f(p)} {f(h)} {f(pm)} {f(hm)} {f(t)} | {ratio(p, h, 6)} {ratio(pm, hm, 8)} {ratio(hm, t, 12)} {ratio(pm, t, 14)}")

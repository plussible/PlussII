"""Refresh Tables 3 and 4 of DFO_VS_GLOBAL_BENCHMARKING.md from the raw rows.

    dfo_tables.py <report.md> <raw rows> [<more raw rows> ...]

Rows are grouped by case and solver; the medians, best and worst are taken over the repeats. The lowest median of each
case is written in bold, as the report text says. The rest of the report is kept."""
import json, re, statistics, sys

NAMES = {"pluss DFO ": "DFO ", "matlab ": "MATLAB "}


def label(lib):
    for a, b in NAMES.items():
        if lib.startswith(a):
            return b + lib[len(a):]
    return lib


def g(x, n):
    return f"{x:.{n}g}"


def main():
    report, raws = sys.argv[1], sys.argv[2:]
    data = {}
    for path in raws:
        for line in open(path):
            line = line.strip()
            if line.startswith("{"):
                j = json.loads(line)
                data.setdefault((j["case"], label(j["lib"])), []).append(j)
    lines = open(report).read().split("\n")
    table, missing = 0, []
    cases = {}
    for key, v in data.items():
        cases.setdefault(key[0], []).append((statistics.median(x["objective"] for x in v), key[1]))
    for i, line in enumerate(lines):
        m = re.match(r"\*\*Table (\d+)\.", line)
        if m:
            table = int(m.group(1))
            continue
        if table not in (3, 4) or not line.startswith("|") or line.startswith("|---") or line.startswith("| case"):
            continue
        c = [x.strip() for x in line.strip().strip("|").split("|")]
        v = data.get((c[0], c[1]))
        if v is None:
            missing.append((table, c[0], c[1]))
            continue
        if table == 3:
            obj = [x["objective"] for x in v]
            med = statistics.median(obj)
            low = min(cases[c[0]])[0]
            txt = g(med, 4)
            c[2] = f"**{txt}**" if med <= low + 1e-12 else txt
            c[3], c[4] = g(min(obj), 4), g(max(obj), 4)
        else:
            c[2] = str(int(round(statistics.median(x["evals"] for x in v))))
            c[3] = g(statistics.median(x["ms"] for x in v), 3)
        lines[i] = "| " + " | ".join(c) + " |"
    open(report, "w").write("\n".join(lines))
    for t in missing:
        print("no raw row for", t, file=sys.stderr)


main()

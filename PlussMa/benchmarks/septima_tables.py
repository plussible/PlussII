"""Refresh Tables 3 and 4 of SEPTIMA_BENCHMARKING.md from the raw rows.

    septima_tables.py <report.md> <septima rows> <fmincon rows>

The text of the report is kept; every row of the two tables is looked up by its case and solver."""
import json, re, sys


def rows(path):
    out = {}
    for line in open(path):
        line = line.strip()
        if line.startswith("{"):
            j = json.loads(line)
            out[(re.sub(r"^(pluss|matlab) ", "", j["lib"]), j["case"])] = j
    return out


def g(x, n=10):
    return f"{x:.{n}g}"


def main():
    report, a, b = sys.argv[1:4]
    raw = rows(a)
    raw.update(rows(b))
    lines = open(report).read().split("\n")
    table, missing = 0, []
    for i, line in enumerate(lines):
        m = re.match(r"\*\*Table (\d+)\.", line)
        if m:
            table = int(m.group(1))
            continue
        if table not in (3, 4) or not line.startswith("|") or line.startswith("|---") or line.startswith("| case"):
            continue
        c = [x.strip() for x in line.strip().strip("|").split("|")]
        j = raw.get((c[1], c[0]))
        if j is None:
            missing.append((table, c[0], c[1]))
            continue
        if table == 3:
            c[2], c[3], c[4], c[5] = g(j["objective"]), "yes" if j["ok"] else "no", g(j["viol"], 3), g(j["grad"], 3)
        else:
            c[2], c[3], c[4] = g(j["ms"], 4), str(int(j["iterations"])), str(int(j["evals"]))
        lines[i] = "| " + " | ".join(c) + " |"
    open(report, "w").write("\n".join(lines))
    for t in missing:
        print("no raw row for", t, file=sys.stderr)


main()

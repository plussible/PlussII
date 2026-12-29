#!/usr/bin/env python3
"""Refresh the tables of the Optima against fmincon report from the raw results of one run.

    optima_vs_fmincon_tables.py <report.md> <optima rows> <fmincon rows> [--hessian <optima rows> <fmincon rows>]

The report keeps its text; every row of Tables 2 to 7 (and, with --hessian, Tables 9 and 10) is looked up by its case and
algorithm in the raw rows and its numbers are rewritten in the formats the report uses: objectives to 10 significant digits,
times and differences to 3 and 2, iterations and evaluations as "i / e". A row with no raw counterpart is left alone and named
on standard error. The text between the tables is not touched: read it against the new numbers.
"""
import json, re, sys


def rows(path):
    out = {}
    for line in open(path):
        line = line.strip()
        if line.startswith("{"):
            j = json.loads(line)
            out[(j["lib"], j["case"])] = j
    return out


def num(x):
    return f"{x:.10g}"


def ms(x):
    return f"{x:.3g}"


def diff(a, b):
    return f"{a - b:.2g}"


def yes(j):
    return "yes" if j["ok"] else "no"


def counts(j):
    return f"{int(j['iterations'])} / {int(j['evals'])}"


def main():
    report, optima_path, fmincon_path = sys.argv[1:4]
    opt, fmc = rows(optima_path), rows(fmincon_path)
    hess = None
    if "--hessian" in sys.argv:
        k = sys.argv.index("--hessian")
        hess = (rows(sys.argv[k + 1]), rows(sys.argv[k + 2]))
    lines = open(report).read().split("\n")
    table = 0
    missing = []
    for i, line in enumerate(lines):
        m = re.match(r"\*\*Table (\d+)\.", line)
        if m:
            table = int(m.group(1))
            continue
        if not line.startswith("|") or line.startswith("|---") or line.startswith("| case"):
            continue
        c = [x.strip() for x in line.strip().strip("|").split("|")]
        if table in (2, 3, 4, 5, 6, 7):
            o = opt.get(("pluss optima " + c[1], c[0]))
            if o is None:
                missing.append((table, c[0], c[1]))
                continue
            grad = " gradient supplied" if table in (3, 6) else ""
            f = None
            if table in (2, 3, 5, 6):
                f = fmc.get(("matlab fmincon " + c[4] + grad, c[0]))
                if f is None:
                    missing.append((table, c[0], c[4]))
                    continue
            if table in (2, 3):
                c[2], c[3], c[5], c[6], c[7] = num(o["objective"]), yes(o), num(f["objective"]), yes(f), diff(float(num(o["objective"])), float(num(f["objective"])))
            elif table == 4:
                c[2], c[3], c[4] = num(o["objective"]), yes(o), f"{o['viol']:.2g}"
            elif table in (5, 6):
                c[2], c[3], c[5], c[6] = ms(o["ms"]), counts(o), ms(f["ms"]), counts(f)
            else:
                c[2], c[3] = ms(o["ms"]), counts(o)
            lines[i] = "| " + " | ".join(c) + " |"
        elif table in (9, 10) and hess:
            ho, hf = hess
            for tag, kind in (("quasi-Newton", "quasi-Newton curvature"), ("exact", "exact curvature")):
                pass
            q = ho.get((f"pluss optima {c[1]} (quasi-Newton curvature)", c[0]))
            e = ho.get((f"pluss optima {c[1]} (exact curvature)", c[0]))
            if q is None or e is None:
                missing.append((table, c[0], c[1]))
                continue
            if table == 9:
                c[2], c[3] = num(q["objective"]), num(e["objective"])
                if c[1] == "InternalProtocol":
                    a = hf.get(("matlab fmincon interior-point (gradient supplied)", c[0]))
                    b = hf.get(("matlab fmincon interior-point (gradient and Hessian supplied)", c[0]))
                    if a and b:
                        c[4], c[5] = num(a["objective"]), num(b["objective"])
                    else:
                        missing.append((table, c[0], "fmincon"))
            else:
                c[2], c[3] = counts(q), counts(e)
                if c[1] == "InternalProtocol":
                    a = hf.get(("matlab fmincon interior-point (gradient supplied)", c[0]))
                    b = hf.get(("matlab fmincon interior-point (gradient and Hessian supplied)", c[0]))
                    if a and b:
                        c[4], c[5] = counts(a), counts(b)
                    else:
                        missing.append((table, c[0], "fmincon"))
            lines[i] = "| " + " | ".join(c) + " |"
    open(report, "w").write("\n".join(lines))
    for t in missing:
        print("no raw row for", t, file=sys.stderr)


main()

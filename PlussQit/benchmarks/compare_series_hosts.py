"""Compare complete binary outputs for matching Series cases across two machines."""
import argparse
import json
from pathlib import Path

import numpy as np


def cases(folder, policy):
    report = json.loads((folder / f"{policy}.json").read_text())
    if report["policy"] != policy:
        raise ValueError("Mismatched thread policy")
    values = (folder / f"{policy}-current-1.bin").read_bytes()
    pos, result = 0, {}
    for row in report["cases"]:
        key = tuple(row[k] for k in ("op", "bits", "m", "n", "k"))
        if key in result or not row["errors"]["current"]["passed"]:
            raise ValueError(f"Duplicate case or failed reference check: {key}")
        dtype = {32: "<f4", 64: "<f8"}[row["bits"]]
        data = np.frombuffer(values, dtype=dtype, count=row["count"], offset=pos)
        pos += data.nbytes
        result[key] = data
    if not result or pos != len(values):
        raise ValueError("Unexpected binary length or empty report")
    return result


def compare(left, right):
    if left.keys() != right.keys():
        raise ValueError(f"Case coverage mismatch: {left.keys() ^ right.keys()}")
    for key, a in left.items():
        b = right[key]
        if a.shape != b.shape or not (np.isfinite(a).all() and np.isfinite(b).all()):
            raise ValueError(f"Shape mismatch or nonfinite result: {key}")
        exact = a.tobytes() == b.tobytes()
        arithmetic = key[0] in ("add", "mul", "sub", "div", "broadcast", "relu", "offset", "where_row", "gt_row", "scalar_add")
        rtol, atol = (3e-5, 2e-6) if key[1] == 32 else (1e-11, 1e-12)
        yield dict(case=key, exact=exact, count=a.size,
                   max_abs=float(np.max(np.abs(a.astype(np.float64)-b))),
                   passed=exact or (not arithmetic and bool(np.allclose(a, b, rtol=rtol, atol=atol))))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("reference", "candidate", "output"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    reports = {}
    for policy in ("serial", "default"):
        rows = list(compare(cases(args.reference, policy), cases(args.candidate, policy)))
        reports[policy] = rows
        print(policy, len(rows), "cases,", sum(r["exact"] for r in rows), "bitwise identical,",
              sum(r["passed"] for r in rows), "passed")
    args.output.write_text(json.dumps(reports, indent=2))
    if not all(r["passed"] for rows in reports.values() for r in rows):
        raise SystemExit("Cross-host numerical mismatch")

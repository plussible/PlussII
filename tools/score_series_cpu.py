"""Grade paired Highway runs. Timing bands never waive a numerical failure."""
import csv
import math
import statistics
import sys
from pathlib import Path


def read(path):
    rows = {}
    for line in path.read_text().splitlines():
        fields = line.split()
        if not fields or fields[0] not in {"32", "64", "typed", "math"}:
            continue
        key = tuple(fields[:3])
        values = tuple(map(float, fields[3:]))
        if (key in rows or len(values) != (4 if key[0] == "math" else 2)
                or not all(math.isfinite(v) and v >= 0 for v in values)
                or min(values[:2]) == 0):
            raise ValueError(f"Invalid comparison in {path}: {line}")
        rows[key] = values
    if sum(k[0] == "math" for k in rows) != 12:
        raise ValueError(f"Incomplete math results in {path}")
    return rows


def score(folder):
    rounds = [read(folder / f"highway-{i}.log") for i in range(1, 4)]
    if any(r.keys() != rounds[0].keys() for r in rounds):
        raise ValueError("Inconsistent rounds")
    out = csv.writer(sys.stdout)
    out.writerow(["kind", "size_or_bits", "op", "pluss_over_highway", "timing",
                  "pluss_ulp", "highway_ulp", "accuracy"])
    failures = []
    for key in rounds[0]:
        rows = [r[key] for r in rounds]
        ratio = statistics.median(r[0]/r[1] for r in rows)
        band = .05 if key[0] != "math" and key[2] in {"add","sub","mul","div"} else 0
        timing = "faster" if ratio < 1-band else "slower" if ratio > 1+band else "parity"
        accuracy = ["", "", ""]
        if key[0] == "math":
            a, b = (max(r[i] for r in rows) for i in (2, 3))
            accuracy = [a, b, "lower" if a < b else "higher" if a > b else "equal"]
            if a > {"32": 1, "64": 4}[key[1]]:
                failures.append(key)
        out.writerow([*key, ratio, timing, *accuracy])
    if failures:
        raise ValueError(f"ULP limits exceeded: {failures}")


if __name__ == "__main__":
    score(Path(sys.argv[1]))

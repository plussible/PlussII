#!/usr/bin/env python3
"""Measure Plussist lookup quality against the bundled documentation index."""

import argparse
import json
from pathlib import Path
import statistics
import time

from pluss_cli.pluss_ask import rank


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("index", type=Path, help="ask-index.json produced by bundle_docs.py")
    parser.add_argument("--cases", type=Path, default=Path(__file__).resolve().parents[1] / "tests/plussist_search_cases.json")
    args = parser.parse_args()
    entries = json.loads(args.index.read_text(encoding="utf-8"))
    cases = json.loads(args.cases.read_text(encoding="utf-8"))
    failures, elapsed = [], []
    for case in cases:
        start = time.perf_counter()
        results = rank(case["query"], entries, 3)
        elapsed.append(time.perf_counter() - start)
        if case["expected"] not in {row["slug"] for row in results}:
            failures.append((case["query"], case["expected"], [row["slug"] for row in results]))
    print(f"pages={len(entries)} cases={len(cases)} top3={(len(cases) - len(failures)) / len(cases):.1%} "
          f"median_ms={statistics.median(elapsed) * 1000:.1f} max_ms={max(elapsed) * 1000:.1f}")
    for query, expected, actual in failures:
        print(f"MISS {query}: expected {expected}, got {actual}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())

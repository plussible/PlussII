#!/usr/bin/env python3
"""Measure native C++ pluss ask retrieval and out-of-domain abstention."""

import argparse
import json
from pathlib import Path
import statistics
import subprocess
import time
from collections import Counter


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("pluss", type=Path, help="the built C++ pluss executable in an SDK")
    parser.add_argument("--cases", type=Path, default=Path(__file__).resolve().parents[1] / "tests/ask_search_cases.json")
    args = parser.parse_args()
    cases = json.loads(args.cases.read_text(encoding="utf-8"))
    if not cases or any(not isinstance(c.get("query"), str) or not c["query"].strip() or
                        (c.get("expected") is not None and not isinstance(c["expected"], str)) for c in cases):
        parser.error("cases must contain nonempty queries and a slug or null expectation")
    failures, elapsed = [], []
    by_space = Counter()
    hits = Counter()
    abstentions = 0
    for case in cases:
        start = time.perf_counter()
        result = subprocess.run([str(args.pluss.resolve()), "ask", "--offline", "--search", "--top", "3", case["query"]],
                                capture_output=True, text=True)
        elapsed.append(time.perf_counter() - start)
        urls = [line.strip() for line in result.stdout.splitlines() if line.strip().startswith("https://plussible.org/docs/")]
        selected = urls[:3]
        expected = case["expected"]
        if expected is None:
            abstentions += result.returncode == 0 and not selected
            if result.returncode != 0 or selected:
                failures.append((case["query"], "abstain", selected))
            continue
        space = expected.split("/", 1)[0]
        by_space[space] += 1
        found = result.returncode == 0 and any(url.endswith("/" + expected) for url in selected)
        hits[space] += found
        if not found:
            failures.append((case["query"], expected, selected))
    positives = sum(by_space.values())
    negatives = len(cases) - positives
    sorted_ms = sorted(t * 1000 for t in elapsed)
    p95 = sorted_ms[min(len(sorted_ms) - 1, int(0.95 * len(sorted_ms)))]
    top3 = f"{sum(hits.values()) / positives:.1%}" if positives else "n/a"
    abstention = f"{abstentions / negatives:.1%}" if negatives else "n/a"
    print(f"cases={len(cases)} top3={top3} "
          f"abstention={abstention} "
          f"median_ms={statistics.median(sorted_ms):.1f} p95_ms={p95:.1f} max_ms={max(sorted_ms):.1f}")
    print("by_space=" + " ".join(f"{space}:{hits[space]}/{count}" for space, count in sorted(by_space.items())))
    for query, expected, actual in failures:
        print(f"MISS {query}: expected {expected}, got {actual}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())

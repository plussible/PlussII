#!/usr/bin/env python3
"""Measure the native C++ pluss ask search against a frozen query set."""

import argparse
import json
from pathlib import Path
import statistics
import subprocess
import time


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("pluss", type=Path, help="the built C++ pluss executable in an SDK")
    parser.add_argument("--cases", type=Path, default=Path(__file__).resolve().parents[1] / "tests/ask_search_cases.json")
    args = parser.parse_args()
    cases = json.loads(args.cases.read_text(encoding="utf-8"))
    failures, elapsed = [], []
    for case in cases:
        start = time.perf_counter()
        result = subprocess.run([str(args.pluss.resolve()), "ask", "--offline", "--search", "--top", "3", case["query"]],
                                capture_output=True, text=True)
        elapsed.append(time.perf_counter() - start)
        urls = [line.strip() for line in result.stdout.splitlines() if line.strip().startswith("https://plussible.org/docs/")]
        selected = urls[:3]
        if result.returncode != 0 or not any(url.endswith("/" + case["expected"]) for url in selected):
            failures.append((case["query"], case["expected"], selected))
    print(f"cases={len(cases)} top3={(len(cases) - len(failures)) / len(cases):.1%} "
          f"median_ms={statistics.median(elapsed) * 1000:.1f} max_ms={max(elapsed) * 1000:.1f}")
    for query, expected, actual in failures:
        print(f"MISS {query}: expected {expected}, got {actual}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())

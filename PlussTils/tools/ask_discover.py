"""Discover composable API-rule candidates from public reference pages.

Discovery is deliberately separate from activation: a candidate still needs
dtype/domain checks and compilation against the release SDK before it can be
used by the no-model code generator.
"""

import argparse
import json
from pathlib import Path
import re


SIGNATURE_SECTION = re.compile(r"^## Signatures?\s*$\n(.*?)(?=^## |\Z)", re.M | re.S)
CPP_BLOCK = re.compile(r"```cpp\s*\n(.*?)\n```", re.S)
NOARG_SERIES = re.compile(r"^Series Series::([a-z][a-z0-9_]*)\(\) const$")
SHAPE = re.compile(r"same shape|shape (?:is )?preserved|preserves (?:the |input )?shape|shape-preserving", re.I)
ELEMENTWISE = re.compile(r"elementwise|element-wise|each (?:input )?element", re.I)


def section(body, heading):
    match = re.search(r"^## " + re.escape(heading) + r"\s*$\n(.*?)(?=^## |\Z)", body, re.M | re.S)
    return match.group(1).strip() if match else ""


def discover_series(root):
    folder = Path(root) / "PlussQit/docs/sphinx/api/series"
    candidates = []
    review = []
    noarg = 0
    for path in sorted(folder.glob("*.md")):
        body = path.read_text(encoding="utf-8")
        signatures = SIGNATURE_SECTION.search(body)
        if not signatures:
            continue
        block = CPP_BLOCK.search(signatures.group(1))
        if not block:
            continue
        lines = block.group(1).splitlines()
        signature = next((line.strip() for line in lines if NOARG_SERIES.fullmatch(line.strip()) and
                          NOARG_SERIES.fullmatch(line.strip()).group(1) == path.stem), None)
        if not signature:
            continue
        noarg += 1
        returns = section(body, "Returns")
        description = section(body, "What It Does")
        shape = SHAPE.search(returns)
        elementwise = ELEMENTWISE.search(description)
        input_rules = section(body, "Input Rules")
        row = {"method": path.stem, "slug": f"qit/api/series/{path.stem}", "signature": signature}
        if shape and elementwise and not input_rules:
            aliases = [path.stem]
            if "_" in path.stem:
                aliases.append(path.stem.replace("_", " "))
            candidates.append({**row, "rule": path.stem, "inputs": ["SeriesAny"], "output": "$0",
                               "kind": "transform", "arguments": "", "aliases": aliases,
                               "evidence": [shape.group(0), elementwise.group(0)]})
        else:
            reasons = []
            if not shape:
                reasons.append("shape not explicit in Returns")
            if not elementwise:
                reasons.append("elementwise behavior not explicit in What It Does")
            if input_rules:
                reasons.append("dtype or input rules need a guard")
            review.append({**row, "reasons": reasons})
    return {"schema": 1, "family": "Series no-argument methods", "noarg_methods": noarg,
            "candidates": candidates, "needs_review": review}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_root", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    report = discover_series(args.source_root)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"Series no-argument methods: {report['noarg_methods']}; "
          f"candidate rules: {len(report['candidates'])}; "
          f"need semantic review: {len(report['needs_review'])}")


if __name__ == "__main__":
    main()

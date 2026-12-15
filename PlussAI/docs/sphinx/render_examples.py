#!/usr/bin/env python3
"""Fill documentation pages with example programs and their real output.

A page marks each example with a pair of comments:

    <!-- example: NodeA/reference/io/load_1.cpp -->
    <!-- /example -->

The path is relative to PlussAI/examples. Everything between the two comments is
replaced by the program's source and the standard output of a fresh run, so a
page cannot show code or output that was not run. Each program is a target in the
build tree, named plussai_ref_<folders>_<file>, and runs in an empty folder.

Usage (from anywhere, with cpp_env first on PATH):
    render_examples.py api/sonic            # build, run and rewrite
    render_examples.py api/sonic --check    # fail if a page is stale
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

DOCS = Path(__file__).resolve().parent
ROOT = DOCS.parents[2]
EXAMPLES = ROOT / "PlussAI" / "examples"
BUILD = Path(os.environ.get("PLUSS_BUILD_DIR", ROOT / "build_cpp_env"))
BLOCK = re.compile(r"(<!-- example: (\S+) -->\n).*?(<!-- /example -->)", re.S)


def target_of(rel: str) -> str:
    parts = Path(rel).with_suffix("").parts
    # NodeA/reference/io/load_1 -> plussai_ref_io_load_1; NodeA/guide/sounds_1 -> plussai_ref_guide_sounds_1
    skip = parts.index("reference") + 1 if "reference" in parts else 1
    # NodeV is insight: its families share names with sonic's, so its targets carry the framework.
    prefix = "plussai_ref_insight_" if parts[0] == "NodeV" else "plussai_ref_"
    return prefix + "_".join(parts[skip:])


def build(targets: list[str]) -> None:
    subprocess.run(["cmake", "--build", str(BUILD), "-j8", "--target", *targets],
                   check=True, stdout=subprocess.DEVNULL)


def run(target: str) -> str:
    found = [p for p in BUILD.rglob(target) if p.is_file() and os.access(p, os.X_OK)]
    if not found:
        sys.exit(f"{target}: no executable under {BUILD}")
    with tempfile.TemporaryDirectory() as folder:
        done = subprocess.run([str(found[0])], cwd=folder, capture_output=True, text=True, timeout=300)
    if done.returncode != 0:
        sys.exit(f"{target}: exit code {done.returncode}\n{done.stdout[-1500:]}\n{done.stderr[-1500:]}")
    return done.stdout


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("path", help="a page or a folder of pages, relative to this directory")
    ap.add_argument("--check", action="store_true", help="report stale pages, change nothing")
    args = ap.parse_args()

    start = DOCS / args.path
    pages = [start] if start.is_file() else sorted(start.rglob("*.md"))
    wanted = sorted({m.group(2) for p in pages for m in BLOCK.finditer(p.read_text(encoding="utf-8"))})
    if not wanted:
        print("no examples found")
        return 0
    build([target_of(rel) for rel in wanted])
    output = {rel: run(target_of(rel)) for rel in wanted}

    stale = 0
    for page in pages:
        old = page.read_text(encoding="utf-8")

        def fill(m: re.Match) -> str:
            rel = m.group(2)
            source = (EXAMPLES / rel).read_text(encoding="utf-8").rstrip()
            return (f"{m.group(1)}```cpp\n{source}\n```\n\nOutput\n\n```text\n"
                    f"{output[rel].rstrip()}\n```\n{m.group(3)}")

        new = BLOCK.sub(fill, old)
        if new != old:
            stale += 1
            print(f"{'stale  ' if args.check else 'written'} {page.relative_to(DOCS)}")
            if not args.check:
                page.write_text(new, encoding="utf-8")
    print(f"{len(wanted)} example(s), {stale} page(s) {'stale' if args.check else 'written'}")
    return 1 if args.check and stale else 0


if __name__ == "__main__":
    raise SystemExit(main())

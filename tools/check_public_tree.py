#!/usr/bin/env python3
"""Reject generated output and machine-specific paths before publication.

Use --changed for the current contribution or --all for the complete tracked tree.
"""

from __future__ import annotations

import pathlib
import re
import subprocess
import sys


ROOT = pathlib.Path(__file__).resolve().parent.parent
LOCAL_PATH = re.compile(
    rb"/Users/(?!user/|runner/|example/|builder/|you/)[^/\s]+/"
    rb"|/home/(?!user/|runner/|example/|builder/|you/)[^/\s]+/"
    rb"|[A-Za-z]:\\Users\\(?!user\\|runner\\|example\\|builder\\|you\\)[^\\\s]+\\"
)
MANIFESTS = {"series_backward_manifest.txt", "series_routing_manifest.txt"}


def generated_path(path: pathlib.PurePosixPath) -> bool:
    parts = path.parts
    return (
        parts[0].startswith(("build_", "build-"))
        or parts[0] in {"build", "scratch"}
        or "_build" in parts
        or any(part.endswith(".dSYM") for part in parts)
        or path.name in MANIFESTS
        or "Temporary" in parts and "Testing" in parts
        or str(path) in {"Makefile", "_probe.txt", ".claude/launch.json"}
    )


def candidate_paths(changed: bool) -> list[str]:
    if changed:
        tracked = subprocess.check_output(["git", "diff", "--name-only", "--diff-filter=ACMR", "-z", "HEAD"], cwd=ROOT)
        untracked = subprocess.check_output(["git", "ls-files", "--others", "--exclude-standard", "-z"], cwd=ROOT)
        return sorted({raw.decode("utf-8", "surrogateescape") for raw in (tracked + untracked).split(b"\0") if raw})
    tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT)
    untracked = subprocess.check_output(["git", "ls-files", "--others", "--exclude-standard", "-z"], cwd=ROOT)
    return sorted({raw.decode("utf-8", "surrogateescape") for raw in (tracked + untracked).split(b"\0") if raw})


def main() -> int:
    if len(sys.argv) > 2 or (len(sys.argv) == 2 and sys.argv[1] not in ("--changed", "--all")):
        print("usage: python3 tools/check_public_tree.py [--changed | --all]", file=sys.stderr)
        return 2
    changed = len(sys.argv) == 2 and sys.argv[1] == "--changed"
    violations = []
    for name in candidate_paths(changed):
        path = pathlib.PurePosixPath(name)
        if generated_path(path):
            violations.append(f"{name}: generated artifact; remove it from the commit and add or check an ignore rule")
            continue
        if name == "tools/check_public_tree.py":
            continue  # This file contains the patterns used to detect paths.
        if parts_vendor(path):
            continue
        file = ROOT / name
        if not file.is_file():
            continue
        try:
            data = file.read_bytes()
        except OSError:
            continue
        if b"\0" in data:
            continue
        match = LOCAL_PATH.search(data)
        if match:
            line = data.count(b"\n", 0, match.start()) + 1
            violations.append(f"{name}:{line}: machine-specific path; replace it with a repo-relative path or a generic placeholder")
    for violation in violations:
        print(f"ERROR: {violation}", file=sys.stderr)
    if violations:
        print(f"Public-tree check failed: {len(violations)} issue(s). Re-run after fixing them.", file=sys.stderr)
    else:
        print(f"Public-tree check passed ({'changed files' if changed else 'tracked tree'}).")
    return 1 if violations else 0


def parts_vendor(path: pathlib.PurePosixPath) -> bool:
    return path.parts[0] == "ExLibs"


if __name__ == "__main__":
    raise SystemExit(main())

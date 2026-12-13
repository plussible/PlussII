#!/usr/bin/env python3
"""Run actionable pre-PR checks on a contribution.

Examples:
  python3 tools/check_contribution.py
  python3 tools/check_contribution.py --base origin/main --pr-body /tmp/pr.md
  python3 tools/check_contribution.py --full --pr-body /tmp/pr.md
"""

from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADINGS = ("What this changes", "How you checked it", "AI assistance", "Checklist", "Limitations")


def git(*args: str) -> subprocess.CompletedProcess[bytes]:
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True)


def changed_paths(base: str) -> list[str]:
    result = git("diff", "--name-only", "--diff-filter=ACMR", "-z", base)
    if result.returncode:
        raise ValueError(f"cannot compare with {base!r}: {result.stderr.decode(errors='replace').strip()}")
    untracked = git("ls-files", "--others", "--exclude-standard", "-z")
    names = {part.decode("utf-8", "surrogateescape") for part in (result.stdout + untracked.stdout).split(b"\0") if part}
    return sorted(names)


def sections(body: str) -> dict[str, str]:
    matches = list(re.finditer(r"^##\s+(.+?)\s*$", body, re.M))
    return {match.group(1).strip(): body[match.end():matches[i + 1].start() if i + 1 < len(matches) else len(body)]
            for i, match in enumerate(matches)}


def check_pr_body(path: pathlib.Path) -> list[str]:
    if not path.is_file():
        return [f"PR body not found: {path}. Save your draft to a file and pass --pr-body PATH."]
    body = path.read_text(encoding="utf-8")
    parts = sections(body)
    errors = []
    for heading in HEADINGS:
        if heading not in parts:
            errors.append(f"PR body needs '## {heading}'. Start from .github/PULL_REQUEST_TEMPLATE.md.")
        elif not re.sub(r"<!--.*?-->", "", parts[heading], flags=re.S).strip():
            errors.append(f"PR body '## {heading}' is empty after template comments; fill it in, or write 'None' where applicable.")
    checks = parts.get("Checklist", "")
    unchecked = [line for line in checks.splitlines() if re.match(r"^-\s*\[\s\]", line)
                 and not re.search(r"\bN/A:\s*\S.{3,}", line, re.I)]
    if unchecked:
        errors.append("PR checklist has unchecked items. Complete them, or write 'N/A: reason' beside each inapplicable item.")
    evidence = re.sub(r"<!--.*?-->", "", parts.get("How you checked it", ""), flags=re.S)
    if evidence.strip() and not re.search(r"\b(?:pluss|cmake|ctest|ninja|make|python3?|clang\+\+|g\+\+)\b", evidence, re.I):
        errors.append("'How you checked it' needs exact build/test/lint commands, or an explicit reason checks could not run.")
    if evidence.strip() and not re.search(r"\b(?:pass(?:ed)?|fail(?:ed)?|not run|could not run|blocked|success|exit\s*[=:]?\s*0)\b", evidence, re.I):
        errors.append("'How you checked it' needs each command's result (passed, failed, or not run with a reason).")
    if evidence.strip() and not re.search(r"\b(?:macos|darwin|linux|windows|ubuntu|clang|gcc|msvc|compiler|platform|not applicable|n/a)\b", evidence, re.I):
        errors.append("'How you checked it' needs the platform and compiler, or an explicit N/A for a docs-only change.")
    assistance = re.sub(r"<!--.*?-->", "", parts.get("AI assistance", ""), flags=re.S).strip()
    if assistance and assistance.lower() not in ("none", "no", "no ai", "no ai assistance", "not used"):
        if len(assistance.split()) < 5:
            errors.append("'AI assistance' needs the tool name and what it did; identify substantial generated code or text. Write 'None' if unused.")
    return errors


def run_check(label: str, argv: list[str]) -> bool:
    command = ' '.join(argv)
    if len(command) > 180:
        command = f"{argv[0]} {argv[1]} ... ({len(argv) - 2} paths)"
    print(f"\n== {label} ==\n$ {command}", flush=True)
    result = subprocess.run(argv, cwd=ROOT, text=True, capture_output=True)
    if result.stdout:
        print(result.stdout.rstrip())
    if result.stderr:
        print(result.stderr.rstrip(), file=sys.stderr)
    if result.returncode:
        print(f"ERROR: {label} failed (exit {result.returncode}); fix the messages above and rerun.", file=sys.stderr)
        return False
    print(f"PASS: {label}")
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--base", default="HEAD", help="compare with this Git revision (use origin/main for a complete PR)")
    parser.add_argument("--pr-body", type=pathlib.Path, help="validate a draft PR description against the project template")
    parser.add_argument("--full", action="store_true", help="check all tracked files and all published docs")
    args = parser.parse_args()
    try:
        changed = changed_paths(args.base)
    except ValueError as error:
        parser.error(str(error))
    print(f"Contribution check: {len(changed)} changed/new file(s) against {args.base}.")
    good = True
    good &= run_check("Whitespace", ["git", "diff", "--check", args.base])
    good &= run_check("Public tree", [sys.executable, "tools/check_public_tree.py", "--all" if args.full else "--changed"])
    docs = [path for path in changed if (path.startswith("docs/sphinx/") or "/docs/" in path)
            and (path.endswith(".md") or path.endswith(".md.in"))]
    if args.full or docs:
        good &= run_check("Published documentation types", [sys.executable, "tools/docs_lint_types.py", "--check", *([] if args.full else docs)])
    if args.full or any(path.startswith("PlussMa/docs/") for path in changed):
        good &= run_check("PlussMa API reference", [sys.executable, "PlussMa/docs/apiref.py", "lint"])
    if args.pr_body:
        errors = check_pr_body(args.pr_body)
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        good &= not errors
        if not errors:
            print("PASS: PR body structure and reported evidence")
    else:
        print("INFO: Pass --pr-body PATH to check the PR disclosure, evidence, checklist, and limitations.")
    print("MANUAL: Review the diff, confirm API names/signatures and edge cases, run relevant tests, "
          "verify numerical claims independently, and confirm rights to contributed material.")
    if good:
        print("Contribution checks passed. Include actual test commands and results in the PR.")
        return 0
    print("Contribution checks failed; address the errors above before requesting review.", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Check that the pages of the pluss command say everything the program does.

For every command (and every `pluss kernel` subcommand) the page must
  * name every option and environment variable that `pluss help <command>` names,
  * have an "Exit codes" section when the help has an EXIT CODE part, listing each code the help lists,
and the environment page must name every variable the program reads.

    python3 tools/check_cli_docs.py [--pluss path/to/pluss]    exits 1 when a page is missing something
"""
import argparse
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
API = os.path.join(ROOT, "PlussTils", "docs", "sphinx", "api")
SOURCES = os.path.join(ROOT, "PlussTils", "tools", "pluss_cli")

COMMANDS = ["run", "build", "package", "install", "cache", "test", "check", "update", "doc", "ask", "chronicle", "new", "init",
            "kernel", "setup", "doctor", "version", "help"]
KERNEL = ["install", "check", "list", "rename", "remove", "clean", "prepare", "purge"]
# Words that appear in help text but are not options of that command.
NOT_OPTIONS = {"--help"}


def help_text(pluss, *words):
    return subprocess.run([pluss, "help", *words], capture_output=True, text=True).stdout


def tokens(text):
    text = re.split(r"(?m)^EXAMPLES?\b", text)[0]  # an example may use any argument of its own
    found = set(re.findall(r"(?<![\w-])(--[a-z][a-z0-9-]+)", text))
    found |= set(re.findall(r"\b(PLUSS_[A-Z0-9_]+)\b", text))
    found |= set(re.findall(r"(?m)^\s+(-[a-zA-Z]),", text))  # a short option such as -k
    return found - NOT_OPTIONS


def exit_codes(text):
    match = re.search(r"(?ms)^EXIT CODE\n(.*?)(?:\n\n[A-Z]|\Z)", text)
    return sorted(set(re.findall(r"(?<![\w.])([0-9])\s", match.group(1) + " "))) if match else []


def page_of(*words):
    if words[0] == "kernel" and len(words) > 1:
        return os.path.join(API, "cli-kernel", words[1] + ".md")
    return os.path.join(API, "cli-" + words[0] + ".md")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--pluss", default=os.path.join(ROOT, "tool", "pluss"))
    pluss = parser.parse_args().pluss
    problems = []

    def check(words):
        path = page_of(*words)
        name = "pluss " + " ".join(words)
        if not os.path.isfile(path):
            problems.append(f"{name}: no page {os.path.relpath(path, ROOT)}")
            return
        page = open(path, encoding="utf-8").read()
        text = help_text(pluss, *words)
        for token in sorted(tokens(text)):
            if token not in page:
                problems.append(f"{name}: {token} is in the help but not on its page")
        codes = exit_codes(text)
        if codes:
            if not re.search(r"(?m)^## Exit codes?\b", page):
                problems.append(f"{name}: the page has no \"Exit codes\" section")
            else:
                section = re.split(r"(?m)^## Exit codes?\b", page)[1].split("\n## ")[0]
                for code in codes:
                    if not re.search(r"(?<![\w.])`?" + code + r"`?(?![\w.])", section):
                        problems.append(f"{name}: exit code {code} is in the help but not in its \"Exit codes\" section")

    for command in COMMANDS:
        check([command])
    for sub in KERNEL:
        check(["kernel", sub])

    # Every variable the program reads is on the environment page.
    code = ""
    for path in glob.glob(os.path.join(SOURCES, "*.h")) + glob.glob(os.path.join(SOURCES, "*.cpp")):
        code += open(path, encoding="utf-8", errors="replace").read()
    read = set(re.findall(r'(?:getenv|variable|env_value|environment)\("([A-Z][A-Z0-9_]+)"', code))
    page = open(os.path.join(API, "cli-environment.md"), encoding="utf-8").read()
    for name in sorted(read):
        if name not in page:
            problems.append(f"environment: {name} is read by the program but not on the environment page")

    for line in problems:
        print(line)
    print(f"{len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())

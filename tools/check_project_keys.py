#!/usr/bin/env python3
"""Every key that plussmap.toml accepts is on a documentation page.

The keys are read from the reader's own source (the sets it checks names against), so a key added there and not written up
fails here. Usage: python3 tools/check_project_keys.py
"""
import pathlib
import re
import sys

TOP = pathlib.Path(__file__).resolve().parent.parent
SOURCE = (TOP / "PlussTils/tools/pluss_cli/project_file.h").read_text()
PAGES = "\n".join(p.read_text() for p in sorted((TOP / "PlussTils/docs/sphinx/api").glob("cli-*.md")))
PAGES += "\n" + "\n".join(p.read_text() for p in sorted((TOP / "PlussTils/docs/sphinx/manual/pluss_build").glob("*.md")))

keys = set()
for line in SOURCE.splitlines():
    if not re.search(r"only\(|setting_keys\(|known =|taken =|known\s*=|for \(const char\* key : \{", line):
        continue
    for body in re.findall(r"\{([^{}]*)\}", line):
        keys.update(re.findall(r'"([a-z][a-z0-9-]*)"', body))
# a key the reader reads one at a time
keys.update(re.findall(r'(?:string_of|list_into|bool_of|number_of|int_of)\([^,]+,\s*"([a-z][a-z0-9-]*)"', SOURCE))
# platform names and table names are words of the file, not keys; the file's own tables are checked as tables
tables = {"project", "all", "option", "check", "platform", "target", "programs", "dependency", "generate", "profile", "pack", "package", "libraries", "executables", "tests", "macos", "linux", "windows"}
missing = sorted(k for k in keys - tables if f"`{k}`" not in PAGES and f"{k} =" not in PAGES and f".{k}]" not in PAGES)
for key in sorted(tables):
    if f"[{key}" not in PAGES and f".{key}]" not in PAGES:
        missing.append("[" + key + "]")
for key in missing:
    print("not documented:", key)
print(len(keys), "keys read from the reader;", len(missing), "not documented")
sys.exit(1 if missing else 0)

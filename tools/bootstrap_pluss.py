#!/usr/bin/env python3
"""Compile `pluss` from this source tree with nothing but a C++ compiler, so that it can then build PlussII.

    python3 tools/bootstrap_pluss.py            # makes tool/pluss
    tool/pluss build --project

The compiler is CXX, or c++ (clang++ on Windows).
"""

import os
import pathlib
import re
import subprocess
import sys

try:
    import tomllib
except ImportError:
    sys.exit("bootstrap_pluss.py needs Python 3.11 or newer")

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "tool").resolve()
WINDOWS = os.name == "nt"

compiler = os.environ.get("CXX") or ("clang++" if WINDOWS else "c++")
described = subprocess.run([compiler, "--version"], capture_output=True, text=True, check=True).stdout.splitlines()[0]

# pluss/version.h, filled in from the same template and values the project file uses.
with open(ROOT / "plussmap.toml", "rb") as project:
    version = tomllib.load(project)["generate"]["version"]
values = dict(version["values"])
values["PLUSS_RELEASE_CHANNEL"] = os.environ.get("PLUSS_RELEASE_CHANNEL") or "development"
values["CMAKE_CXX_COMPILER_ID"] = "Clang" if "clang" in described.lower() else "GNU"
found = re.search(r"\d+\.\d+(\.\d+)?", described)
values["CMAKE_CXX_COMPILER_VERSION"] = found.group(0) if found else "unknown"
header = (ROOT / version["template"]).read_text(encoding="utf-8")
for name, value in values.items():
    header = header.replace("@%s@" % name, value).replace("${%s}" % name, value)
generated = OUT / "include" / version["output"]
generated.parent.mkdir(parents=True, exist_ok=True)
generated.write_text(header, encoding="utf-8")

# The list of documentation pages that `pluss doc` looks names up in.
index_folder = OUT / "include" / "pluss" / "tils"
subprocess.run([sys.executable, str(ROOT / "PlussTils" / "tools" / "gen_doc_index.py"), str(ROOT),
                str(index_folder / "doc_index.inc")], check=True)

program = OUT / ("pluss.exe" if WINDOWS else "pluss")
command = [compiler, "-std=c++20", "-O2", "-I", str(OUT / "include"), "-I", str(ROOT / "PlussQit" / "include"),
           "-I", str(index_folder), str(ROOT / "PlussTils" / "src" / "doc" / "doc.cpp"),
           str(ROOT / "PlussTils" / "tools" / "pluss_cli" / "main.cpp"), "-o", str(program)]
if sys.platform.startswith("linux"):
    command.insert(3, "-pthread")
subprocess.run(command, check=True)
print(program)

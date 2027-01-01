#!/usr/bin/env python3
"""Fail when a download holds something that is not ready to be released.

  python tools/check_release_contents.py <folder of the download, or its zip>

Work under construction is committed to main and kept out of the download: a program or library named in HELD_BACK must not
be in it, and PlussBI is limited to the files it already shipped (ALLOWED_BI). To release one of them, take it out of this
list in the same change that puts it in [package] of plussmap.toml.
"""
import pathlib
import re
import sys
import zipfile

# Paths (relative to the download's folder) that must not appear, as regular expressions.
HELD_BACK = [
    r"PlussApp",                      # the application work under construction
    r"(^|/)pluss_app",                # its programs and libraries
    r"(^|/)libPlussApp",
    r"include/pluss/app(\.h|/)",      # its public headers
    r"(^|/)pluss_bi_editor",          # the PlussBI editor
    r"include/BI_tools/",             # the PlussBI editor's headers
    r"(^|/)libPlussBI[A-Za-z]+\.",    # any PlussBI library beyond the one below
    r"_editor_",                      # editor assets
]

# PlussBI as it was first shipped: these files may be in the download, and no others under include/pluss/bi.
ALLOWED_BI = {
    "include/pluss/bi/bi.h", "include/pluss/bi/dashboard_assets.h", "include/pluss/bi/serve.h", "include/pluss/bi/session.h",
    "include/pluss/bi/specs.h", "include/pluss/bi/studio.h", "include/pluss/bi/detail/browser_launch.h",
    "include/pluss/bi/detail/json_lite.h",
}


def names(target):
    target = pathlib.Path(target)
    if target.is_file():
        with zipfile.ZipFile(target) as z:
            listed = [n for n in z.namelist() if not n.endswith("/")]
        top = {n.split("/", 1)[0] for n in listed}
        cut = (top.pop() + "/") if len(top) == 1 else ""
        return [n[len(cut):] for n in listed]
    return [p.relative_to(target).as_posix() for p in target.rglob("*") if p.is_file() or p.is_symlink()]


def problems(files):
    found = []
    for name in sorted(files):
        if name.startswith("include/pluss/bi/") and name not in ALLOWED_BI:
            found.append(f"{name}: PlussBI is not released beyond what it shipped first")
            continue
        for pattern in HELD_BACK:
            if re.search(pattern, name):
                found.append(f"{name}: held back ({pattern})")
                break
    return found


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    files = names(sys.argv[1])
    found = problems(files)
    if found:
        print("The download holds work that is not ready to be released:")
        for line in found:
            print("  " + line)
        return 1
    print(f"Download contents audit passed: {len(files)} files, nothing held back")
    return 0


if __name__ == "__main__":
    sys.exit(main())

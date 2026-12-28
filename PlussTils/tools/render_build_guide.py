#!/usr/bin/env python3
"""Fills the build guide with real files and real output.

The guide's pages are in PlussTils/docs/sphinx/manual/pluss_build/. Each worked step is kept as a permanent project under
PlussTils/examples/pluss_build/<project>/, and a page shows it with two kinds of marker:

  <!-- file: <project>/<path> -->     ... <!-- /file -->    the file, exactly as it is on disk
  <!-- run: <project> | <command> --> ... <!-- /run -->     the command, and what it printed

A run starts in a copy of the project's folder, with `pluss` meaning the program given by --pluss, and no cache of
an earlier run. Runs of one project on one page follow each other in the same copy, so a page can run `pluss init`
and then `pluss build`. Only what the command prints on its standard output is shown; add `2>&1` to the command to show
the messages `pluss` prints on its error output as well. A command that ends with a code other than 0 is followed by
a line that says so. The folder a step ran in is shown as "." in what it printed.

Usage:
  python3 PlussTils/tools/render_build_guide.py --pluss /path/to/bin/pluss [--check] [page.md ...]

With --check nothing is written; the exit status is 1 when a page differs from a fresh run.
"""
import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
PAGES = ROOT / "PlussTils/docs/sphinx/manual/pluss_build"
PROJECTS = ROOT / "PlussTils/examples/pluss_build"

FILE = re.compile(r"<!-- file: (?P<path>[^ ]+) -->\n(?P<body>.*?)<!-- /file -->", re.S)
RUN = re.compile(r"<!-- run: (?P<project>[^ |]+) \| (?P<command>.+?) -->\n(?P<body>.*?)<!-- /run -->", re.S)
FENCES = {".cpp": "cpp", ".h": "cpp", ".hpp": "cpp", ".pls": "cpp", ".toml": "toml", ".txt": "text", ".md": "text",
          ".csv": "text", ".json": "json", ".in": "text", ".py": "python"}


def file_block(path: str) -> str:
    source = PROJECTS / path
    if not source.is_file():
        sys.exit(f"render_build_guide: {path} is not a file under {PROJECTS}")
    text = source.read_text().rstrip("\n")
    return f"`{pathlib.PurePosixPath(path).relative_to(pathlib.PurePosixPath(path).parts[0])}`:\n\n```{FENCES.get(source.suffix, 'text')}\n{text}\n```\n"


class Runner:
    def __init__(self, pluss: str):
        self.pluss = pathlib.Path(pluss).resolve()
        self.temp = pathlib.Path(tempfile.mkdtemp(prefix="build_guide_"))
        self.shim = self.temp / "shim"
        self.shim.mkdir()
        (self.shim / "pluss").symlink_to(self.pluss)
        self.copies: dict[tuple[str, str], pathlib.Path] = {}
        self.count = 0

    def folder(self, page: str, project: str) -> pathlib.Path:
        key = (page, project)
        if key not in self.copies:
            source = PROJECTS / project
            if not source.is_dir():
                sys.exit(f"render_build_guide: there is no project {project} under {PROJECTS}")
            self.count += 1
            plain = project.split("_", 1)[1] if re.match(r"c\d+_", project) else project  # c2_weather runs as "weather"
            copy = self.temp / f"{self.count}" / plain
            shutil.copytree(source, copy)
            (self.temp / f"{self.count}" / "cache").mkdir()
            self.copies[key] = copy
        return self.copies[key]

    def run(self, page: str, project: str, command: str) -> str:
        folder = self.folder(page, project)
        env = {k: v for k, v in os.environ.items() if k not in ("PLUSS_DEPS", "PLUSS_PREFIX")}
        env.update(PATH=f"{self.shim}:{env['PATH']}", PLUSS_NO_UPDATE_CHECK="1", PLUSS_NO_CHRONICLE="1",
                   PLUSS_CACHE_DIR=str(folder.parent / "cache"))
        done = subprocess.run(["sh", "-c", command], cwd=folder, env=env, capture_output=True, text=True)
        # The folder the step ran in is shown as ".", so no temporary path reaches a page.
        text = done.stdout.replace(str(folder.resolve()), ".").replace(str(folder), ".").rstrip("\n")
        block = f"```bash\n{command}\n```\n\n```text\n{text}\n```\n"
        if done.returncode != 0:
            block += f"\nThe command ends with exit code {done.returncode}.\n"
        return block

    def close(self):
        shutil.rmtree(self.temp, ignore_errors=True)


def render(page: pathlib.Path, runner: Runner) -> str:
    text = page.read_text()
    text = FILE.sub(lambda m: f"<!-- file: {m['path']} -->\n{file_block(m['path'])}<!-- /file -->", text)
    # Runs go in order, so the copy of a project is changed the way the page reads.
    out, last = [], 0
    for m in RUN.finditer(text):
        out.append(text[last:m.start()])
        out.append(f"<!-- run: {m['project']} | {m['command']} -->\n{runner.run(page.name, m['project'], m['command'])}<!-- /run -->")
        last = m.end()
    out.append(text[last:])
    return "".join(out)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--pluss", required=True, help="the pluss program to run the steps with")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("pages", nargs="*")
    args = parser.parse_args()
    pages = [pathlib.Path(p) for p in args.pages] or sorted(PAGES.glob("*.md"))
    runner = Runner(args.pluss)
    stale = 0
    try:
        for page in pages:
            fresh = render(page, runner)
            if fresh != page.read_text():
                stale += 1
                if args.check:
                    print(f"stale: {page}")
                else:
                    page.write_text(fresh)
                    print(f"wrote: {page}")
    finally:
        runner.close()
    return 1 if (args.check and stale) else 0


if __name__ == "__main__":
    sys.exit(main())

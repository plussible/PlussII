"""Runs the BroadAndRigorousTests projects with an installed PlussII, on whichever system this is, and keeps every log.

    python run_broad.py            (from the broad folder; the kernel is registered as 'pluss')
Notebooks run cell by cell through the kernel; the apps run with `pluss run`; the oracles (pandas, SciPy, scikit-learn, PyTorch)
read the same data and print what the projects must agree with. A summary table is written to results/summary.md."""
import os
import pathlib
import platform
import re
import shutil
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent
OUT = ROOT / "results"
WINDOWS = platform.system() == "Windows"
rows = []


def run(label, command, cwd, timeout, env=None):
    log = OUT / "logs" / (re.sub(r"[^\w-]+", "_", label) + ".txt")
    log.parent.mkdir(parents=True, exist_ok=True)
    start = time.time()
    try:
        process = subprocess.Popen([shutil.which(command[0]) or command[0], *command[1:]], cwd=cwd, env={**os.environ, **(env or {})},
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
    except OSError as e:
        message = "could not start %s in %s: %s (which: %s)" % (command[0], cwd, e, shutil.which(command[0]))
        log.write_text(message + "\n", encoding="utf-8")
        rows.append((label, "could not start", 0))
        print("::group::%s -> could not start\n%s\n::endgroup::" % (label, message), flush=True)
        return 1
    try:
        output = process.communicate(timeout=timeout)[0]
        code = process.returncode
    except subprocess.TimeoutExpired:
        if WINDOWS:
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], capture_output=True)
        else:
            process.kill()
        output = process.communicate(timeout=60)[0]
        code = "timed out"
    text = output.decode("utf-8", "replace")
    log.write_text("$ %s\n%s\nexit: %s\n" % (" ".join(command), text, code), encoding="utf-8")
    rows.append((label, code, round(time.time() - start)))
    print("::group::%s -> %s (%ds)\n%s\n::endgroup::" % (label, code, rows[-1][2], text[-3500:]), flush=True)
    return code


def main():
    OUT.mkdir(exist_ok=True)
    for project in ROOT.glob("[0-9][0-9]_*"):
        for folder in ("results", "models", "notebooks"):
            (project / folder).mkdir(exist_ok=True)
    data = ROOT / "data" / "market"
    run("data", [sys.executable, "fetch_data.py", str(data)], ROOT, 900)
    env = {"BROAD_DATA": str(data), "PYTHONUTF8": "1", "INTERRUPT_SCALE": "4"}
    for nb in sorted(ROOT.glob("*/notebooks/*.ipynb")):
        run("notebook " + nb.parent.parent.name + "/" + nb.stem, [sys.executable, str(ROOT / "checks" / "run_notebook.py"), str(nb), "pluss", "--timeout", "900"], ROOT, 3000, env)
        for extra in nb.parent.glob("*.transcript.txt"):
            shutil.copy(extra, OUT / (nb.parent.parent.name + "_" + extra.name))
    run("edit loop", [sys.executable, str(ROOT / "checks" / "edit_session.py"), str(ROOT / "10_edit_loop"), "pluss"], ROOT, 1500, env)
    for app in sorted(ROOT.glob("*/src/apps/*.cpp")):
        project = app.parent.parent.parent
        run("app " + project.name + "/" + app.stem, ["pluss", "run", "src/apps/" + app.name], project, 1500, env)
    for oracle in sorted((ROOT / "checks").glob("*_oracle.py")):
        run("oracle " + oracle.stem, [sys.executable, str(oracle)], ROOT, 900, env)
    table = ["| step | exit | seconds |", "|---|---|---|"] + ["| %s | %s | %d |" % r for r in rows]
    (OUT / "summary.md").write_text("\n".join(table) + "\n")
    print("\n".join(table))
    bad = [r for r in rows if r[1] != 0]
    print("%d step(s) did not finish cleanly" % len(bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

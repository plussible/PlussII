#!/usr/bin/env python3
"""Stress the build engine of a PlussII download on this system.

    python3 tools/stress_pluss_build.py path/to/download/bin/pluss

It goes past tools/check_pluss_build.py: a project of many targets, rebuilds that touch only what changed, two builds at
once in one build folder, a build that is killed halfway and then repeated, damaged files in the cache, a header that
is deleted, a source that is renamed, paths with spaces and non-ASCII letters, a read-only source tree, many errors at
once, and the exit codes and arguments of `pluss run`. Exit status 0 means every check passed.
"""
import os
import pathlib
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
import threading
import re
import time

PLUSS = str(pathlib.Path(sys.argv[1]).resolve())
WINDOWS = os.name == "nt"
TOP = pathlib.Path(tempfile.mkdtemp(prefix="pluss stress "))
ENV = dict(os.environ, PLUSS_CACHE_DIR=str(TOP / "cache"))
failures = []


def run(*args, cwd, timeout=1500, env=None, stdin=None):
    return subprocess.run([PLUSS, *args], cwd=cwd, env=env or ENV, capture_output=True, text=True, timeout=timeout,
                          errors="replace", input=stdin)


def check(name, ok, result=None):
    print(("ok    " if ok else "FAIL  ") + name, flush=True)
    if not ok:
        failures.append(name)
        if result is not None:
            seen = compiled(result)
            steps = len(re.findall(r"^\[ *\d+/\d+\] ", result.stderr + result.stdout, re.M))
            print("      exit %s, %d compile steps and %d steps in all printed\n--- stdout\n%s\n--- stderr\n%s\n---"
                  % (result.returncode, seen, steps, result.stdout[-2000:], result.stderr[-4000:]), flush=True)


def write(root, name, text):
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def compiled(result):
    """How many compile steps a verbose build ran."""
    import re
    return len(re.findall(r"\] compile ", result.stderr + result.stdout))


LIBS, PROGRAMS = 12, 30


def make_project(root, libs=LIBS, programs=PROGRAMS):
    toml = '[project]\nname = "wide"\n\n'
    for i in range(libs):
        previous = 'deps = ["lib%d"]\n' % (i - 1) if i else ""
        toml += '[target.lib%d]\ntype = "static"\nsources = ["lib%d/*.cpp"]\npublic-include = ["lib%d/include"]\n%s\n' % (i, i, i, previous)
        write(root, "lib%d/include/lib%d.h" % (i, i), "#pragma once\n%sint lib%d_value();\n" % ('#include "lib%d.h"\n' % (i - 1) if i else "", i))
        write(root, "lib%d/lib%d.cpp" % (i, i), '#include "lib%d.h"\nint lib%d_value() { return %d%s; }\n' % (i, i, i, " + lib%d_value()" % (i - 1) if i else ""))
    for j in range(programs):
        lib = j % libs
        toml += '[target.prog%d]\nsources = ["progs/prog%d.cpp"]\ndeps = ["lib%d"]\n\n' % (j, j, lib)
        write(root, "progs/prog%d.cpp" % j, '#include <iostream>\n#include "lib%d.h"\nint main() { std::cout << lib%d_value() << std::endl; }\n' % (lib, lib))
    write(root, "plussmap.toml", toml)


def triangular(n):
    return n * (n + 1) // 2


# ---- a wide project --------------------------------------------------------------------------------------
wide = TOP / "wide project"
make_project(wide)
build_dir = str(TOP / "out wide")
started = time.time()
r = run("build", "--build-dir", build_dir, "--verbose", cwd=wide)
first = time.time() - started
check("a project of %d libraries and %d programs builds" % (LIBS, PROGRAMS), r.returncode == 0 and compiled(r) >= LIBS + PROGRAMS, r)
for line in r.stderr.splitlines():
    if "was written while" in line:
        print("note  " + line, flush=True)
found = [p for p in pathlib.Path(build_dir).rglob("prog5*") if p.is_file() and os.access(p, os.X_OK) and p.suffix in ("", ".exe")]
r5 = subprocess.run([str(found[0])], capture_output=True, text=True) if found else None
check("a program of the project prints what its libraries compute", r5 is not None and r5.stdout.strip() == str(triangular(5 % LIBS)), r5)
started = time.time()
r = run("build", "--build-dir", build_dir, "--verbose", cwd=wide)
check("nothing changed: nothing is compiled and the second build is quicker", r.returncode == 0 and compiled(r) == 0 and time.time() - started < first, r)

write(wide, "lib%d/lib%d.cpp" % (LIBS - 1, LIBS - 1), '#include "lib%d.h"\nint lib%d_value() { return 1000; }\n' % (LIBS - 1, LIBS - 1))
r = run("build", "--build-dir", build_dir, "--verbose", cwd=wide)
check("a changed leaf source rebuilds only that file and what links to it", r.returncode == 0 and 1 <= compiled(r) <= 2, r)
header = wide / ("lib0/include/lib0.h")
header.write_text(header.read_text() + "\n// touched\n")
r = run("build", "--build-dir", build_dir, "--verbose", cwd=wide)
check("a changed root header rebuilds every file that includes it", r.returncode == 0 and compiled(r) >= LIBS + PROGRAMS - 2, r)
r = run("build", "--build-dir", build_dir, "--verbose", cwd=wide)
check("and then nothing again", r.returncode == 0 and compiled(r) == 0, r)

# ---- two builds at once ------------------------------------------------------------------------------------
shared = TOP / "shared project"
make_project(shared, 6, 12)
shared_dir = str(TOP / "out shared")
results = []
def build_once():
    results.append(run("build", "--build-dir", shared_dir, cwd=shared))
threads = [threading.Thread(target=build_once) for _ in range(3)]
[t.start() for t in threads]
[t.join() for t in threads]
check("three builds at once in one build folder all succeed", all(x.returncode == 0 for x in results), next((x for x in results if x.returncode), None))
r = run("build", "--build-dir", shared_dir, "--verbose", cwd=shared)
check("and leave a build that is complete: nothing left to compile", r.returncode == 0 and compiled(r) == 0, r)

# ---- a build killed halfway ----------------------------------------------------------------------------------
killed = TOP / "killed project"
make_project(killed, 8, 24)
killed_dir = str(TOP / "out killed")
process = subprocess.Popen([PLUSS, "build", "--build-dir", killed_dir, "--jobs", "2"], cwd=killed, env=ENV, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(4)
if WINDOWS:
    # Ctrl-C ends the build and the compilers it started; kill() alone would leave them writing object files afterwards.
    subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], capture_output=True)
else:
    process.send_signal(signal.SIGINT)
try:
    process.wait(timeout=120)
except subprocess.TimeoutExpired:
    process.kill()
    process.wait()
r = run("build", "--build-dir", killed_dir, cwd=killed)
check("a build stopped halfway is finished by the next one", r.returncode == 0, r)
r = run("build", "--build-dir", killed_dir, "--verbose", cwd=killed)
check("and the one after that has nothing to do", r.returncode == 0 and compiled(r) == 0, r)

# ---- damaged files in the build folder ----------------------------------------------------------------------
objects = [p for p in pathlib.Path(killed_dir).rglob("*") if p.is_file() and p.suffix in (".o", ".obj")]
check("the build folder holds object files", len(objects) > 0)
for victim in objects[:3]:
    victim.write_bytes(victim.read_bytes()[:40])
r = run("build", "--build-dir", killed_dir, cwd=killed)
check("an object file cut short is rebuilt or the build says so (never a silent bad link)", r.returncode == 0 or "error" in (r.stderr + r.stdout).lower(), r)
if r.returncode != 0:
    r = run("build", "--build-dir", killed_dir, "--clean", cwd=killed)
    check("--clean recovers from damaged objects", r.returncode == 0, r)

# ---- a header deleted, a source renamed -------------------------------------------------------------------------
edit = TOP / "edit project"
write(edit, "plussmap.toml", '[project]\nname = "edit"\n\n[target.app]\nsources = ["src/*.cpp"]\n')
write(edit, "src/main.cpp", '#include <iostream>\n#include "extra.h"\nint main() { std::cout << extra() << std::endl; }\n')
write(edit, "src/extra.h", "#pragma once\ninline int extra() { return 5; }\n")
r = run("run", cwd=edit)
check("a project with a local header runs", r.returncode == 0 and r.stdout.strip().endswith("5"), r)
(edit / "src/extra.h").unlink()
write(edit, "src/main.cpp", '#include <iostream>\nint main() { std::cout << 6 << std::endl; }\n')
r = run("run", cwd=edit)
check("a header that is deleted and no longer included is not asked for", r.returncode == 0 and r.stdout.strip().endswith("6"), r)
(edit / "src/main.cpp").rename(edit / "src/start.cpp")
r = run("run", cwd=edit)
check("a source renamed is built under its new name", r.returncode == 0 and r.stdout.strip().endswith("6"), r)
write(edit, "src/extra2.cpp", "int helper() { return 1; }\n")
r = run("run", cwd=edit)
check("a source without main added beside it does not break the run", r.returncode == 0, r)
(edit / "src/extra2.cpp").unlink()
r = run("run", cwd=edit)
check("and removed again", r.returncode == 0 and r.stdout.strip().endswith("6"), r)

# ---- unusual paths ----------------------------------------------------------------------------------------------
odd = TOP / "unic\u00f6de d\u00e9j\u00e0  vu" / "pro ject"
write(odd, "plussmap.toml", '[project]\nname = "odd"\n\n[target.app]\nsources = ["a b/main.cpp"]\n')
write(odd, "a b/main.cpp", '#include <iostream>\nint main(int argc, char** argv) { std::cout << argc << std::endl; }\n')
r = run("run", "--", "x y", "z", cwd=odd)
check("a path with spaces and accents, arguments with spaces", r.returncode == 0 and r.stdout.strip().endswith("3"), r)

# ---- a read-only source tree ----------------------------------------------------------------------------------
if not WINDOWS:
    ro = TOP / "read only project"
    write(ro, "plussmap.toml", '[project]\nname = "ro"\n\n[target.app]\nsources = ["main.cpp"]\n')
    write(ro, "main.cpp", '#include <iostream>\nint main() { std::cout << "ro" << std::endl; }\n')
    for p in [ro / "main.cpp", ro / "plussmap.toml"]:
        p.chmod(stat.S_IREAD)
    ro.chmod(stat.S_IREAD | stat.S_IEXEC)
    r = run("run", cwd=ro)
    ro.chmod(stat.S_IRWXU)
    check("a source tree that cannot be written to builds into the cache", r.returncode == 0 and r.stdout.strip().endswith("ro") and not any(ro.glob("*.o")), r)

# ---- many errors at once ----------------------------------------------------------------------------------------
errors = TOP / "errors project"
text = "".join("int bad%d() { return missing%d; }\n" % (i, i) for i in range(80))
write(errors, "plussmap.toml", '[project]\nname = "errs"\n\n[target.app]\nsources = ["main.cpp", "more.cpp"]\n')
write(errors, "main.cpp", "int main() {}\n" + text)
write(errors, "more.cpp", text.replace("bad", "worse"))
r = run("build", "--keep-going", cwd=errors)
check("two sources with 80 errors each: both are reported, exit 1", r.returncode == 1 and "main.cpp" in r.stderr and "more.cpp" in r.stderr, r)
r = run("build", cwd=errors)
check("without --keep-going the build stops with exit 1", r.returncode == 1, r)

# ---- run: exit codes, standard input ----------------------------------------------------------------------------
codes = TOP / "codes project"
write(codes, "plussmap.toml", '[project]\nname = "codes"\n\n[target.app]\nsources = ["main.cpp"]\n')
write(codes, "main.cpp", '#include <iostream>\n#include <string>\nint main() { std::string s; std::getline(std::cin, s); std::cout << "got " << s << std::endl; return 7; }\n')
r = run("run", cwd=codes, stdin="hello\n")
check("the program's standard input arrives and its exit code is kept", r.returncode == 7 and "got hello" in r.stdout, r)
write(codes, "main.cpp", '#include <cstdlib>\nint main() { std::abort(); }\n')
r = run("run", cwd=codes)
check("a program that aborts gives a non-zero exit, not a hang", r.returncode != 0, r)

# ---- a project one folder down and --project -------------------------------------------------------------------------
r = run("build", "--build-dir", str(TOP / "out sub"), cwd=wide / "progs")
check("a build started in a folder below the project finds its plussmap.toml", r.returncode == 0, r)

# ---- the clean flag only deletes what pluss built --------------------------------------------------------------------
marker = pathlib.Path(build_dir) / "keep_me.txt"
marker.write_text("mine")
r = run("build", "--build-dir", build_dir, "--clean", cwd=wide)
check("--clean builds again", r.returncode == 0, r)
check("--clean leaves a file of the user's own in the build folder", marker.exists())

print("%d check(s) failed" % len(failures) if failures else "all checks passed", flush=True)
shutil.rmtree(TOP, ignore_errors=True)
sys.exit(1 if failures else 0)

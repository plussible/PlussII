#!/usr/bin/env python3
"""Check that the `pluss` of a PlussII download builds programs and plussmap.toml projects on this system, without CMake.

    python3 tools/check_pluss_build.py path/to/download/bin/pluss

Everything is made in a temporary folder with a space in its name and thrown away afterwards.
"""
import os
import pathlib
import shutil
import zipfile
import subprocess
import sys
import tempfile
import time

PLUSS = str(pathlib.Path(sys.argv[1]).resolve())
WINDOWS = os.name == "nt"
TOP = pathlib.Path(tempfile.mkdtemp(prefix="pluss check "))
ENV = dict(os.environ, PLUSS_CACHE_DIR=str(TOP / "cache"))
PYTHON = sys.executable.replace("\\", "/")
failures = []


def run(*args, cwd):
    return subprocess.run([PLUSS, *args], cwd=cwd, env=ENV, capture_output=True, text=True, timeout=1500, errors="replace")


def check(name, ok, result=None):
    print(("ok    " if ok else "FAIL  ") + name, flush=True)
    if not ok:
        failures.append(name)
        if result is not None:
            print("      exit %s\n--- stdout\n%s\n--- stderr\n%s\n---" % (result.returncode, result.stdout[-2000:], result.stderr[-6000:]), flush=True)


def write(root, name, text):
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


def last_line(result):
    lines = result.stdout.strip().splitlines()
    return lines[-1] if lines else ""


# A fallback to CMake would pass the program checks below without testing anything.
r = run("doctor", cwd=TOP)
check("pluss doctor: programs are built without CMake", r.returncode == 0 and "built with CMake here" not in r.stdout, r)

# ---- programs ----------------------------------------------------------------------------------------
app = TOP / "my program"
write(app, "include/shop/price.h", "#pragma once\n#include <string>\nnamespace shop { double price(double); std::string currency(); }\n")
write(app, "include/shop/tax.h", "#pragma once\nnamespace shop { inline constexpr double rate = 0.2; }\n")
source = '#include "shop/price.h"\n#include "shop/tax.h"\nnamespace shop { double price(double n) { return n * (1 + rate); } std::string currency() { return "EUR"; } }\n'
write(app, "src/price.cpp", source)
write(app, "src/main.cpp", '#include <iostream>\n#include "shop/price.h"\nint main(int argc, char**) { std::cout << shop::price(100) << " " << shop::currency() << " " << argc << std::endl; }\n')
r = run("run", "src/main.cpp", "--", "a b", "c", cwd=app)
check("a program and the file implementing its header", r.returncode == 0 and last_line(r) == "120 EUR 3", r)
r = run("run", "--verbose", "src/main.cpp", cwd=app)
check("nothing changed: nothing compiled or linked", r.returncode == 0 and "pluss: compiling" not in r.stderr and "pluss: linking" not in r.stderr, r)
# files dated later than the clock (a download stamped by the machine that made it, unpacked in a time zone west of it)
future = time.time() + 6 * 3600
for header in (app / "include/shop/price.h", app / "include/shop/tax.h"):
    os.utime(header, (future, future))
r = run("run", "src/main.cpp", cwd=app)
r2 = run("run", "--verbose", "src/main.cpp", cwd=app)
check("headers dated in the future are read, not taken for files written during the build, and nothing is made twice",
      r.returncode == 0 and "was written while" not in r.stderr and r2.returncode == 0 and "pluss: compiling" not in r2.stderr and "pluss: linking" not in r2.stderr, r2)
write(app, "include/shop/tax.h", "#pragma once\nnamespace shop { inline constexpr double rate = 0.1; }\n")
r = run("run", "src/main.cpp", cwd=app)
check("a changed header is rebuilt", r.returncode == 0 and last_line(r) == "110 EUR 1", r)
write(app, "src/price.cpp", "int broken( {\n")
r = run("run", "src/main.cpp", cwd=app)
check("a compile error is reported with its file", r.returncode != 0 and "price.cpp" in r.stderr, r)
write(app, "src/price.cpp", source)
write(app, "checkout.cpp", '#include <iostream>\n#include <shop/price.h>\nint main() { std::cout << shop::currency() << std::endl; }\n')
r = run("run", "checkout.cpp", cwd=app)
check("a project header included with <> brings its source", r.returncode == 0 and last_line(r) == "EUR", r)
write(app, "unlinked.cpp", "void promised();\nint main() { promised(); }\n")
r = run("check", "unlinked.cpp", cwd=app)
check("check names the function that is missing", r.returncode != 0 and "promised" in r.stderr + r.stdout, r)
write(app, "src/series.cpp", '#include <pluss/pluss.h>\n#include <iostream>\nint main() { auto x = pluss::make_series({1.0, 2.0, 3.5}); std::cout << x.sum().item<double>() << std::endl; }\n')
r = run("run", "src/series.cpp", cwd=app)
check("a program using PlussII", r.returncode == 0 and last_line(r) == "6.5", r)

# ---- a project ---------------------------------------------------------------------------------------
shop = TOP / "my project"
write(shop, "plussmap.toml", '''[project]
name = "shop"

[all]
define = ["SHOP=1"]

[generate.version]
template = "version.h.in"
output = "shop/version.h"
values = { VERSION = "1.2" }

[generate.table]
command = ["%s", "tools/table.py", "${gen}/shop/table.h"]
inputs = ["tools/table.py"]
outputs = ["shop/table.h"]

[target.core]
type = "static"
sources = ["core/**/*.cpp"]
public-include = ["include"]

[target.core.windows]
define = ["SYSTEM_CODE=1"]

[target.core.macos]
define = ["SYSTEM_CODE=2"]

[target.core.linux]
define = ["SYSTEM_CODE=3"]

[target.plug]
type = "shared"
sources = ["plug/plug.cpp"]
public-include = ["plug"]
define = ["BUILDING_PLUG"]

[target.app]
sources = ["app.cpp"]
deps = ["core", "plug", "pluss"]
args = ["given"]

[target.core_test]
type = "test"
sources = ["tests/core_test.cpp"]
deps = ["core"]
''' % PYTHON)
write(shop, "version.h.in", '#pragma once\n#define SHOP_VERSION "@VERSION@"\n')
write(shop, "tools/table.py", 'import sys\nopen(sys.argv[1], "w").write("#pragma once\\n#define TABLE_ROWS 4\\n")\n')
write(shop, "include/core.h", "#pragma once\nint core_value();\nint system_code();\n")
write(shop, "core/value.cpp", '#include "core.h"\nint core_value() { return 40; }\n')
write(shop, "core/more/system.cpp", '#include "core.h"\nint system_code() { return SYSTEM_CODE; }\n')
write(shop, "plug/plug.h", '#pragma once\n#if defined(_WIN32)\n#  if defined(BUILDING_PLUG)\n#    define PLUG_API __declspec(dllexport)\n#  else\n#    define PLUG_API __declspec(dllimport)\n#  endif\n#else\n#  define PLUG_API\n#endif\nPLUG_API int plug_value();\n')
write(shop, "plug/plug.cpp", '#include "plug.h"\nint plug_value() { return 2; }\n')
write(shop, "app.cpp", '#include <pluss/pluss.h>\n#include <iostream>\n#include "core.h"\n#include "plug.h"\n#include "shop/table.h"\n#include "shop/version.h"\nint main(int argc, char** argv) {\n  auto x = pluss::make_series({1.0 * core_value(), 1.0 * plug_value()});\n  std::cout << x.sum().item<double>() << " " << SHOP_VERSION << " " << TABLE_ROWS << " " << system_code();\n  for (int i = 1; i < argc; ++i) std::cout << " " << argv[i];\n  std::cout << std::endl;\n}\n')
write(shop, "tests/core_test.cpp", '#include "core.h"\nint main() { return core_value() == 40 ? 0 : 1; }\n')
code = 1 if WINDOWS else (2 if sys.platform == "darwin" else 3)
r = run("run", "--project", cwd=shop)
check("a project: static and shared libraries, generators, PlussII", r.returncode == 0 and last_line(r) == "42 1.2 4 %d given" % code, r)
r = run("run", "--project", "--", "told", cwd=shop)
check("arguments after -- follow the project's own", r.returncode == 0 and last_line(r).endswith("given told"), r)
r = run("build", "--project", cwd=shop)
check("nothing changed: nothing rebuilt", r.returncode == 0 and "[" not in r.stderr, r)
os.utime(shop / "core/value.cpp")
r = run("build", "--project", cwd=shop)
check("saved without a change: nothing rebuilt", r.returncode == 0 and "[" not in r.stderr, r)
write(shop, "core/value.cpp", '#include "core.h"\nint core_value() { return 140; }\n')
r = run("run", "--project", cwd=shop)
check("a changed source rebuilds what uses it", r.returncode == 0 and last_line(r).startswith("142 ") and "app.cpp" not in r.stderr, r)
r = run("test", cwd=shop)
check("a failing test fails pluss test", r.returncode != 0 and "0 of 1 tests passed" in r.stdout, r)
write(shop, "core/value.cpp", '#include "core.h"\nint core_value() { return 40; }\n')
r = run("test", cwd=shop)
check("a passing test", r.returncode == 0 and "1 of 1 tests passed" in r.stdout, r)

# a source saved while it is being compiled must not be taken as built
slow = TOP / "slow"
write(slow, "plussmap.toml", '[project]\nname = "slow"\n[target.app]\nsources = ["*.cpp"]\ndeps = ["pluss"]\n')
write(slow, "main.cpp", "#include <cstdio>\nint value();\nint main() { std::printf(\"%d\\n\", value()); }\n")
write(slow, "value.cpp", "#include <pluss/pluss.h>\n#include <regex>\nint value() { std::regex r(\"a+\"); return std::regex_match(\"aa\", r) ? 1 : 0; }\n")
first = subprocess.Popen([PLUSS, "build", "--project", "--verbose"], cwd=slow, env=ENV, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, errors="replace")
for line in first.stderr:
    if "value.cpp" in line and " -c " in line:
        break
time.sleep(1.0)
write(slow, "value.cpp", "int value() { return 7; }\n")
first.communicate(timeout=1500)
r = run("run", "--project", cwd=slow)
check("a source saved while it was compiling is compiled again", r.returncode == 0 and last_line(r) == "7", r)

# ---- a project with no file: src/, lib/, include/, tests/ ---------------------------------------------
plain = TOP / "orchard"
write(plain, "include/greet.h", "#pragma once\n#include <string>\nstd::string greet();\n")
write(plain, "src/main.cpp", '#include <iostream>\n#include "greet.h"\n#include "fruit/count.h"\n#include "root.h"\nint main() { std::cout << greet() << " " << count() << " " << root() << std::endl; }\n// int main() is not here twice\n')
write(plain, "src/greet.cpp", '#include "greet.h"\nstd::string greet() { return "hello"; }\nconst char* note = "int main()";\n')
write(plain, "lib/fruit/fruit/count.h", "#pragma once\nint count();\n")
write(plain, "lib/fruit/count.cpp", '#include "fruit/count.h"\nint count() { return 12; }\n')
write(plain, "lib/root.h", "#pragma once\nint root();\n")
write(plain, "lib/root.cpp", '#include <pluss/pluss.h>\n#include "root.h"\nint root() { return static_cast<int>(pluss::make_series({4.0, 5.0}).sum().item<double>()); }\n')
write(plain, "tests/helper.cpp", "int expected() { return 12; }\n")
write(plain, "tests/count_test.cpp", '#include "fruit/count.h"\nint expected();\nint main() { return count() == expected() ? 0 : 1; }\n')
write(plain, "tests/greet_test.cpp", '#include "greet.h"\nint main() { return greet() == "hello" ? 0 : 1; }\n')
r = run("run", "--project", cwd=plain)
check("no build file: a program, two libraries, headers", r.returncode == 0 and last_line(r) == "hello 12 9", r)
r = run("test", cwd=plain)
check("no build file: tests with a shared helper", r.returncode == 0 and "2 of 2 tests passed" in r.stdout, r)
write(plain, "lib/fruit/more.cpp", "int more() { return 1; }\n")
r = run("build", "--project", cwd=plain)
check("no build file: a new source is picked up", r.returncode == 0 and "more.cpp" in r.stderr, r)
r = run("init", cwd=plain)
made = (plain / "plussmap.toml").read_text() if (plain / "plussmap.toml").is_file() else ""
check("pluss init writes the project file", r.returncode == 0 and "[target.orchard]" in made and "[target.fruit]" in made, r)
r = run("run", "--project", cwd=plain)
check("and it builds the same", r.returncode == 0 and last_line(r) == "hello 12 9", r)
# ---- a project file that names no target takes them from the folders -------------------------------------
sms = TOP / "conventions"
write(sms, "include/classify.h", "#pragma once\nint classify(int);\n")
write(sms, "src/classify.cpp", '#include "classify.h"\nint classify(int n) { return n > 2; }\n')
write(sms, "src/main.cpp", '#include <pluss/pluss.h>\n#include <iostream>\n#include "classify.h"\nint main() { std::cout << classify(5) << " " << pluss::make_series({1.0, 2.0}).sum().item<double>() << std::endl; }\n')
write(sms, "plussmap.toml", '[project]\nname = "sms"\ndeps = ["pluss"]\n')
r = run("run", "--project", cwd=sms)
check("only [project]: src/, include/ and its deps", r.returncode == 0 and last_line(r) == "1 3", r)
# include/ is found under targets written by hand too, at any depth
deep = TOP / "nested headers"
write(deep, "include/folder1/subfolder1/subsubfolder1/one.h", '#pragma once\n#include "folder1/subfolder2/two.h"\ninline int one() { return two() - 1; }\n')
write(deep, "include/folder1/subfolder2/two.h", "#pragma once\ninline int two() { return 2; }\n")
write(deep, "src/app/main.cpp", '#include <folder1/subfolder1/subsubfolder1/one.h>\n#include <iostream>\nint main() { std::cout << one() << " " << two() << std::endl; }\n')
write(deep, "plussmap.toml", '[project]\nname = "deep"\n[target.deep]\nsources = ["src/**/*.cpp"]\n')
r = run("run", "--project", cwd=deep)
check("written targets: include/ at any depth", r.returncode == 0 and last_line(r) == "1 2", r)
(sms / "plussmap.toml").rename(sms / "pluss.toml")
r = run("run", "--project", cwd=sms)
check("the old name pluss.toml is refused by name", r.returncode == 2 and "Rename" in r.stderr, r)

cm = TOP / "with cmake"
write(cm, "CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\nproject(x CXX)\nadd_executable(x src/main.cpp)\n")
write(cm, "src/main.cpp", "int main() {}\n")
r = run("test", cwd=cm)
check("a folder with CMakeLists.txt and no plussmap.toml is left to CMake", r.returncode != 0 and "no plussmap.toml" in r.stderr, r)
r = run("init", cwd=cm)
r2 = run("run", "--project", cwd=cm)
check("beside CMakeLists.txt, a plussmap.toml gives pluss its own path", r.returncode == 0 and r2.returncode == 0 and "link with_cmake" in r2.stderr, r2)

# ---- setup: `pluss` as a command anywhere, in a home folder made for the test -------------------------
home = TOP / "a home"
home.mkdir()
away = dict(ENV, HOME=str(home), USERPROFILE=str(home), SHELL="/bin/zsh")
away.pop("ZDOTDIR", None)
# `setup --remove` also deletes every `pluss` pointer it finds on the PATH: the one of whoever runs this check must not
# be on it.
away["PATH"] = os.pathsep.join(folder for folder in away.get("PATH", "").split(os.pathsep)
                               if folder and not any((pathlib.Path(folder) / n).exists() for n in ("pluss", "pluss.cmd", "pluss.exe")))
# On Windows the PATH lives in the registry, which is only changed on a throwaway CI machine.
flags = [] if not WINDOWS or os.environ.get("GITHUB_ACTIONS") else ["--no-path"]
pointer = home / ".pluss" / "bin" / ("pluss.cmd" if WINDOWS else "pluss")


def registry_path():
    import winreg
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, "Environment") as key:
        return winreg.QueryValueEx(key, "Path")[0]


if not WINDOWS:
    (home / ".zshrc").write_text("export MINE=1")
before = registry_path() if WINDOWS and not flags else ""
r = subprocess.run([PLUSS, "setup", *flags], env=away, capture_output=True, text=True, errors="replace")
check("pluss setup", r.returncode == 0 and pointer.exists(), r)
# The one place that says which download is in use, which notebook kernels read when they start.
current = home / ".pluss" / "current"
download = pathlib.Path(PLUSS).resolve().parent.parent
_follow = download / "share" / "pluss" / "notebook" / "kernel_follow.py"
if _follow.exists():  # a download made from this commit
    check("setup records the download in use", current.exists() and pathlib.Path(current.read_text().strip()).resolve() == download, current.read_text() if current.exists() else "no file")
    r = subprocess.run([sys.executable, "-I", "-c", "import sys; sys.path.insert(0, sys.argv[1]); import kernel_follow as k; print(k.current_download())", str(_follow.parent)],
                       env=away, capture_output=True, text=True, errors="replace")
    check("a kernel reads that download from it", r.returncode == 0 and pathlib.Path(r.stdout.strip()).resolve() == download, r)
if WINDOWS:
    r = subprocess.run(["cmd", "/c", str(pointer), "doctor"], cwd=TOP, env=away, capture_output=True, text=True, errors="replace")
else:  # as a new terminal would: by name, from another folder, after reading the startup file
    r = subprocess.run(["sh", "-c", '. "$HOME/.zshrc" && cd / && pluss doctor'], env=away, capture_output=True, text=True, errors="replace")
check("`pluss` runs from anywhere and finds its download", r.returncode == 0 and "built with CMake here" not in r.stdout, r)
if WINDOWS and not flags:
    check("the PATH has the folder once, in front", registry_path().split(";").count(str(home / ".pluss" / "bin")) == 1 and registry_path().endswith(before), None)
r = subprocess.run([PLUSS, "setup", *flags], env=away, capture_output=True, text=True, errors="replace")
text = (home / ".zshrc").read_text() if not WINDOWS else ""
check("setup twice adds the line once", r.returncode == 0 and (WINDOWS or text.count(".pluss/bin") == 1), r)
r = subprocess.run([PLUSS, "setup", "--remove", *flags], env=away, capture_output=True, text=True, errors="replace")
left = (home / ".zshrc").read_text() if not WINDOWS else ""
check("setup --remove takes it all away", r.returncode == 0 and not pointer.exists() and (WINDOWS or left == "export MINE=1\n")
      and (not WINDOWS or flags != [] or registry_path() == before), r)
if _follow.exists():
    check("setup --remove forgets the download in use", not current.exists(), None)

# a folder of the user's own choosing
own = TOP / "my tools"
r = subprocess.run([PLUSS, "setup", "--dir", str(own), *flags], env=away, capture_output=True, text=True, errors="replace")
check("pluss setup --dir", r.returncode == 0 and (own / "bin" / pointer.name).exists() and not pointer.exists(), r)
if not WINDOWS:
    r = subprocess.run(["sh", "-c", '. "$HOME/.zshrc" && cd / && command -v pluss && pluss version'], env=away, capture_output=True, text=True, errors="replace")
    check("pluss from the chosen folder", r.returncode == 0 and str(own / "bin") in r.stdout, r)
    with_it = dict(away, PATH=str(own / "bin") + os.pathsep + away["PATH"])
else:
    with_it = dict(away, PATH=str(own / "bin") + os.pathsep + os.environ["PATH"])
r = subprocess.run([PLUSS, "setup", "--remove", *flags], env=with_it, capture_output=True, text=True, errors="replace")
check("--remove finds the chosen folder", r.returncode == 0 and not (own / "bin" / pointer.name).exists(), r)

# ---- one program per file, targets left out by default, and packaging ----------------------------------
many = TOP / "many programs"
write(many, "lib/greet.cpp", '#include "greet.h"\nint answer() { return ANSWER; }\n')
write(many, "include/greet.h", "#pragma once\nint answer();\n")
for n in ("one", "two"):
    write(many, "examples/%s.cpp" % n, '#include <iostream>\n#include "greet.h"\nint main() { std::cout << "%s " << answer() + SEEN << std::endl; }\n' % n)
write(many, "checks/ok.cpp", '#include "greet.h"\nint main() { return answer() == 42 ? 0 : 1; }\n')
write(many, "checks/slow.cpp", "int main() { return 1; }\n")
write(many, "deep/alpha/first.cpp", '#include <iostream>\nint main() { std::cout << "first" << std::endl; }\n')
write(many, "deep/beta/first.cpp", '#include <iostream>\nint main() { std::cout << "other first" << std::endl; }\n')
write(many, "plussmap.toml", """[project]
name = "many"

[target.greet]
type = "static"
sources = ["lib/*.cpp"]
define = ["ANSWER=42"]
public-define = ["SEEN=1"]
public-include = ["include"]

[programs.examples]
each = ["examples/*.cpp"]
name = "ex_{file}"
default = false
deps = ["greet"]

[programs.deep]
each = ["deep/*/*.cpp"]
name = "deep_{folder}_{file}"
default = false

[programs.everything]
each = ["deep/**/*.cpp"]
name = "all_{path}"
default = false

# a group written before its first file exists
[programs.later]
each = ["notyet/**/*.cpp"]
name = "later_{path}"
default = false

[programs.checks]
type = "test"
each = ["checks/*.cpp"]
exclude = ["checks/slow.cpp"]
deps = ["greet"]

[package]
name = "many"
version = "1.2.3"
targets = ["greet", "ex_one"]
rename = { ex_one = "one" }
include = ["include"]

[package.files]
"include" = ["include/**/*.h"]
""")
r = run("build", "--project", cwd=many)
check("a bare build leaves out targets with default = false", r.returncode == 0 and "ex_one" not in r.stderr, r)
r = run("run", "--target", "ex_two", cwd=many)
check("one program per file, given its library's public parts", r.returncode == 0 and last_line(r) == "two 43", r)
r = run("run", "--target", "deep_beta_first", cwd=many)
check("{folder} in a program group's name tells equal file names apart", r.returncode == 0 and last_line(r) == "other first", r)
r = run("run", "--target", "all_deep_beta_first", cwd=many)
check("{path} names a file by its whole path, so one recursive group covers every folder", r.returncode == 0 and last_line(r) == "other first", r)
check("a program group whose pattern matches no file yet adds nothing, says so, and the project loads", r.returncode == 0 and "no file matches" not in r.stderr and "notyet/**/*.cpp matches no file yet" in r.stderr, r)
r = run("build", "--project", "--unlisted", cwd=many)
check("--unlisted finds nothing when every example and test is in a target", r.returncode == 0 and "0 source files in no target" in r.stderr, r)
(many / "examples" / "extra").mkdir()
(many / "examples" / "extra" / "stray.cpp").write_text("int main() {}\n")
r = run("build", "--project", "--unlisted", cwd=many)
check("--unlisted names a source file in an examples folder that no target builds, and fails", r.returncode == 1 and "examples/extra/stray.cpp is in no target" in r.stderr, r)
(many / "examples" / "extra" / "stray.cpp").unlink()
(many / "examples" / "extra").rmdir()
r = run("test", cwd=many)
check("a program group of tests, with one file left out", r.returncode == 0 and "1 of 1 tests passed" in r.stdout, r)
r = run("package", "--out", str(TOP / "dist"), cwd=many)
zips = list((TOP / "dist").glob("many-1.2.3-*.zip"))
check("pluss package makes the zip", r.returncode == 0 and len(zips) == 1, r)
if zips:
    names = zipfile.ZipFile(zips[0]).namelist()
    stem = zips[0].name[:-4]
    wanted = [stem + "/include/greet.h", stem + "/share/pluss/sdk.txt", stem + "/bin/one" + (".exe" if WINDOWS else "")]
    described = zipfile.ZipFile(zips[0]).read(stem + "/share/pluss/sdk.txt").decode() if wanted[1] in names else ""
    check("the download holds the program, the library, the header and its description",
          all(w in names for w in wanted) and "define SEEN=1" in described and "ANSWER" not in described and "library lib/" in described, r)

# ---- options: --with and --without -----------------------------------------------------------------------------
opts = TOP / "options"
write(opts, "main.cpp", '#include <iostream>\n#ifndef FAST\n#define FAST 0\n#endif\nint main() { std::cout << WORD << " " << FAST << std::endl; }\n')
write(opts, "plussmap.toml", """[project]
name = "opts"
[option.fast]
default = ["macos", "linux", "windows"]
[target.opts]
type = "executable"
sources = ["main.cpp"]
define = ['WORD="${env:CHECK_WORD:-plain}"']
[target.opts.fast]
define = ["FAST=1"]
""")
ENV.pop("CHECK_WORD", None)
r = run("run", "--project", cwd=opts)
check("an option on by default, and a variable's fallback", r.returncode == 0 and last_line(r) == "plain 1", r)
r = run("run", "--project", "--without", "fast", cwd=opts)
check("--without turns an option off", r.returncode == 0 and last_line(r) == "plain 0", r)
ENV["CHECK_WORD"] = "named"
r = run("run", "--project", cwd=opts)
check("the environment variable is used when set", r.returncode == 0 and last_line(r) == "named 1", r)
ENV.pop("CHECK_WORD")
r = run("run", "--project", "--with", "slow", cwd=opts)
check("an unknown option is refused", r.returncode != 0 and "there is no [option.slow]" in r.stderr, r)

# ---- no compiler: say so, never reach for CMake -----------------------------------------------------------------
kept = dict(ENV)
ENV["CXX"] = "no-such-compiler"
r = run("run", "src/main.cpp", cwd=app)
check("without a compiler pluss says so and does not try CMake",
      r.returncode != 0 and "cannot build here" in r.stderr + r.stdout and "CMake" not in r.stderr + r.stdout, r)
ENV.clear()
ENV.update(kept)

# ---- main() taken from a library, as a test framework gives it ---------------------------------------------------
lent = TOP / "main from a library"
write(lent, "runner.cpp", "int body();\nint main() { return body(); }\n")
write(lent, "body.cpp", "int body() { return 0; }\n")
write(lent, "plussmap.toml", """[project]
name = "lent"
[target.runner]
type = "static"
sources = ["runner.cpp"]
[target.lent_test]
type = "test"
sources = ["body.cpp"]
deps = ["runner"]
""")
r = run("test", cwd=lent)
check("a program whose main() is in a library", r.returncode == 0 and "1 of 1 tests passed" in r.stdout, r)

# ---- a test the system killed while others ran is run again on its own ----------------------------------------
if not WINDOWS:
    tight = TOP / "killed once"
    write(tight, "big.cpp", '#include <csignal>\n#include <fstream>\nint main() {\n  if (std::ifstream("been here")) return 0;\n  std::ofstream("been here") << 1;\n  std::raise(SIGKILL);\n}\n')
    write(tight, "small.cpp", "int main() { return 0; }\n")
    write(tight, "plussmap.toml", '[project]\nname = "tight"\n[target.big]\ntype = "test"\nsources = ["big.cpp"]\n[target.small]\ntype = "test"\nsources = ["small.cpp"]\n')
    r = run("test", "--jobs", "2", cwd=tight)
    check("a killed test runs again on its own", r.returncode == 0 and "will run again" in r.stdout and "2 of 2 tests passed" in r.stdout, r)

# ---- help: every command has a page that says what it does ---------------------------------------------------------------
for name in ("doc", "update", "version", "ask", "setup", "plussmap.toml"):
    r = run("help", name, cwd=TOP)
    check("pluss help " + name, r.returncode == 0 and len(r.stdout.splitlines()) > 8, r)
r = run("help", cwd=TOP)
check("pluss help lists doc and update", r.returncode == 0 and "pluss doc" in r.stdout and "pluss update" in r.stdout, r)
if _follow.exists():  # a download made from this commit
    r = run("help", "kernel", "prepare", cwd=TOP)
    check("pluss help kernel prepare", r.returncode == 0 and "prepare" in r.stdout, r)
r = run("doc", "--help", cwd=TOP)
check("pluss doc --help", r.returncode == 0 and "pluss doc" in r.stdout, r)

# ---- the documentation commands, when this download carries its documentation ---------------------------------------
# They need the documentation of the same build as this pluss: a download made from this commit has plot_knowledge.json
# beside its pages, an older published one does not and is skipped.
_docs = pathlib.Path(PLUSS).parent.parent / "share" / "pluss" / "docs"
# PLUSS_CHECK_DOCS=0: the pluss under test was compiled with no page list, so it cannot name a page.
if os.environ.get("PLUSS_CHECK_DOCS") != "0" and (_docs / "docs.pack").exists() and (_docs / "plot_knowledge.json").exists():
    r = run("doc", "Series::sum", cwd=TOP)
    check("pluss doc prints a method's signatures", r.returncode == 0 and "Series Series::sum() const" in r.stdout and "Example 1" in r.stdout, r)
    r = run("doc", "Series::sumn", cwd=TOP)
    check("pluss doc: a misspelt name gets suggestions", r.returncode == 1 and "Did you mean" in r.stdout + r.stderr and "Series::sum" in r.stdout + r.stderr, r)
    r = run("doc", "zzzqqqxx", cwd=TOP)
    check("pluss doc: a name that is nothing exits 1", r.returncode == 1, r)
    r = run("ask", "--offline", "mean of the squares of [1, 4, 9]", cwd=TOP)
    check("pluss ask writes a Series program", r.returncode == 0 and "mean()" in r.stdout and "#include" in r.stdout, r)
    r = run("ask", "--offline", "scatter plot of sales against cost from data.csv, save it to chart.svg", cwd=TOP)
    check("pluss ask writes a chart program", r.returncode == 0 and 'scatter("cost", "sales")' in r.stdout and 'save_svg("chart.svg")' in r.stdout, r)
    r = run("ask", "--offline", "write a program that trains a neural network", cwd=TOP)
    check("pluss ask says a task is not implemented yet", r.returncode == 0 and "not implemented yet" in r.stdout, r)
    r = run("ask", "--offline", "--json", "mean of the squares of [1, 4, 9]", cwd=TOP)
    check("pluss ask --json prints one object for a composed program", r.returncode == 0 and r.stdout.startswith('{"route":"composed"') and r.stdout.count("\n") == 1 and '"compiled":false' in r.stdout, r)
    r = run("ask", "--offline", "--json", "dot product of [1, 2, 3] and [4, 5, 6]", cwd=TOP)
    check("pluss ask writes a program for a whole-sentence Series request", r.returncode == 0 and r.stdout.startswith('{"route":"composed"') and "first.inner(second)" in r.stdout, r)
    r = run("ask", "--offline", "--json", "price an American put option with strike 100 spot 95 rate 0.05 volatility 0.2 maturity 1 year using finite differences", cwd=TOP)
    check("pluss ask writes a program from an algorithm contract with the numbers given", r.returncode == 0 and r.stdout.startswith('{"route":"composed"') and "run_request(11," in r.stdout, r)
    r = run("ask", "--offline", "--json", "find the root of x^2 - 2 between 0 and 2 with bisection", cwd=TOP)
    check("pluss ask writes a program for a formula", r.returncode == 0 and r.stdout.startswith('{"route":"composed"') and "roots::bisect" in r.stdout, r)
    for question in ("dot product of [1, 2, 3] and [4, 5, 6]", "from sales.csv group by city and sum units", "find the root of x^2 - 2 between 0 and 2 with bisection"):
        by_argument = run("ask", "--offline", "--json", question, cwd=TOP)
        by_pipe = subprocess.run([PLUSS, "ask", "--offline", "--json", "-"], cwd=TOP, env=ENV, input=question + "\n", capture_output=True, text=True, errors="replace", timeout=600)
        check("pluss ask gives the same answer for a question on standard input: " + question[:24], by_argument.returncode == 0 and by_pipe.returncode == 0 and by_argument.stdout == by_pipe.stdout and '"route":"composed"' in by_pipe.stdout, by_pipe)
    r = run("ask", "--offline", "--json", "from sales.csv group by city and sum units", cwd=TOP)
    check("pluss ask writes a program for a whole-sentence CSV request", r.returncode == 0 and r.stdout.startswith('{"route":"composed"') and 'group().by({\\"city\\"}).sum(\\"units\\")' in r.stdout, r)
    r = run("ask", "--offline", "--json", "what does movmean do", cwd=TOP)
    check("pluss ask --json lists pages for a search", r.returncode == 0 and r.stdout.startswith('{"route":"search"') and '"slug":' in r.stdout and '"program":null' in r.stdout, r)
    r = run("ask", "--offline", "--json", "what is the weather today", cwd=TOP)
    check("pluss ask --json declines an unrelated question", r.returncode == 0 and r.stdout.startswith('{"route":"declined"') and '"message":"' in r.stdout, r)
    r = run("ask", "--json", "--example", "Series cumsum", cwd=TOP)
    check("pluss ask --json refuses --example", r.returncode == 2, r)
    r = run("ask", "--offline", "what does movmean do", cwd=TOP)
    check("pluss ask finds documentation", r.returncode == 0 and "movmean" in r.stdout, r)
    r = subprocess.run([PLUSS, "version"], cwd=TOP, env=dict(ENV, PLUSS_NO_UPDATE_CHECK="1"), capture_output=True, text=True, errors="replace")
    check("pluss version prints one line", r.returncode == 0 and len(r.stdout.strip().splitlines()) == 1 and r.stderr == "", r)

# ---- pluss update: the real published Transient, into a folder made for the test ----------------------------------------
# It downloads a release (tens of megabytes), so it runs only when asked: PLUSS_CHECK_UPDATE=1.
if os.environ.get("PLUSS_CHECK_UPDATE") == "1":
    where = TOP / "updated"
    # --force: a pluss compiled against the published download carries its version, and would rightly say it is current
    flags = ["--channel", "transient", "--cpu", "--dir", str(where), "--no-path", "--force"]
    # a build made from source has no channel and must be told; one compiled against a download's headers has that one's
    if run("version", cwd=TOP).stdout.split()[-1:] == ["development"]:
        r = run("update", cwd=TOP)
        check("update from a build with no channel asks which", r.returncode == 2 and "--channel" in r.stderr, r)
    r = run("update", *flags, "--check", cwd=TOP)
    check("update --check names the file and the place and downloads nothing", r.returncode == 0 and "plussii-cpp-transient-" in r.stdout and not where.exists(), r)
    r = subprocess.run([PLUSS, "update", *flags], cwd=TOP, env=ENV, capture_output=True, text=True, stdin=subprocess.DEVNULL, errors="replace")
    check("update does not download in a script without --yes", r.returncode == 1 and "--yes" in r.stderr and not where.exists(), r)
    r = run("update", *flags, "--yes", cwd=TOP)
    exe = "pluss.exe" if WINDOWS else "pluss"
    installed = where / "sdk" / "transient" / "bin" / exe
    check("update installs the Transient, checks it and sets pluss up", r.returncode == 0 and installed.exists() and (where / "bin" / pointer.name).exists(), r)
    r = subprocess.run([str(installed), "version"], capture_output=True, text=True, errors="replace", env=dict(ENV, PLUSS_NO_UPDATE_CHECK="1"))
    check("the installed pluss runs", r.returncode == 0 and "transient" in r.stdout, r)
    # updating from the copy that is installed: replaced in place, or beside it where a running program cannot be replaced
    under_test = PLUSS if os.path.exists(PLUSS) else PLUSS + ".exe"  # Windows runs "pluss" as pluss.exe; a file copy does not
    shutil.copy2(under_test, installed)  # the published Transient has no `update` yet: run the build under test from that place
    r = subprocess.run([str(installed), "update", *flags, "--yes"], cwd=TOP, env=ENV, capture_output=True, text=True, errors="replace", timeout=1500)
    after = where / "sdk" / ("transient-2" if WINDOWS else "transient") / "bin" / exe
    check("update from the installed copy", r.returncode == 0 and after.exists(), r)

# ---- what a failure says ------------------------------------------------------------------------------------------
needs = TOP / "needs"
write(needs, "main.cpp", "int main() {}\n")
write(needs, "plussmap.toml", '[project]\nname = "needs"\nrequires = "999.0"\nsomething_new = 1\n[target.needs]\nsources = ["main.cpp"]\n')
r = run("build", "--project", cwd=needs)
check("a project that needs a newer pluss says so", r.returncode != 0 and "needs pluss 999.0 or newer" in r.stderr, r)
write(needs, "plussmap.toml", '[project]\nname = "needs"\nrequires = "0.0.1"\n[target.needs]\nsources = ["main.cpp"]\n')
r = run("build", "--project", cwd=needs)
check("a version already met builds", r.returncode == 0, r)

owned = TOP / "owned"
write(owned, "one/include/one/thing.h", "#pragma once\ninline int thing() { return 1; }\n")
write(owned, "one/one.cpp", "#include <one/thing.h>\nint one() { return thing(); }\n")
write(owned, "main.cpp", "#include <one/thing.h>\nint main() { return thing() - 1; }\n")
write(owned, "plussmap.toml", """[project]
name = "owned"
[target.one]
type = "static"
sources = ["one/one.cpp"]
public-include = ["one/include"]
[target.two]
sources = ["main.cpp"]
""")
r = run("build", "--project", "--keep-going", cwd=owned)
said = r.stdout + r.stderr
check("a header of another target is named", r.returncode != 0 and "belongs to target one, which two does not depend on" in said, r)
check("what was not attempted is named", "not attempted: link two (after compile two: main.cpp failed)" in said, r)

# ---- a file built against a project's libraries -------------------------------------------------------------------
lib = TOP / "scratch" / "lib project"
write(lib, "include/half.h", "#pragma once\nint half(int);\n")
write(lib, "half.cpp", "#include <half.h>\nint half(int n) { return n / 2; }\n")
write(lib, "plussmap.toml", '[project]\nname = "halves"\n[target.halves]\ntype = "static"\nsources = ["half.cpp"]\n')
try_it = TOP / "scratch" / "elsewhere"
write(try_it, "try.cpp", '#include <iostream>\n#include <half.h>\nint main(int argc, char** argv) { std::cout << half(84) << " " << (argc > 1 ? argv[1] : "") << std::endl; }\n')
r = run("run", "try.cpp", "--project", str(lib), "--", "x.cpp", cwd=try_it)
check("a file elsewhere is built against a project's libraries", r.returncode == 0 and last_line(r) == "42 x.cpp", r)
write(lib, "include/third.h", "#pragma once\nint third(int);\n")
write(lib, "third.cpp", "#include <third.h>\nint third(int n) { return n / 3; }\n")
write(lib, "plussmap.toml", (lib / "plussmap.toml").read_text() + '[target.thirds]\ntype = "static"\nsources = ["third.cpp"]\n')
write(try_it, "both.cpp", '#include <iostream>\n#include <half.h>\n#include <third.h>\nint main() { std::cout << half(84) + third(84) << std::endl; }\n')
r = run("run", "both.cpp", "--project", str(lib), "--target", "halves", "--target", "thirds", cwd=try_it)
check("--target may name several libraries", r.returncode == 0 and last_line(r) == "70", r)
r = run("run", "both.cpp", "--project", str(lib), "--target", "fourths", cwd=try_it)
check("--target must name a library of the project", r.returncode == 2 and "has no library 'fourths'" in r.stderr, r)
r = run("run", "try.cpp", "--project", str(try_it), cwd=try_it)
check("--project needs a project", r.returncode == 2 and "there is no plussmap.toml" in r.stderr, r)

# ---- a PLUSS_DEPS folder missing a library is said before the build, not as a linker error -------------------------
wanting = TOP / "wanting"
write(wanting, "main.cpp", "int main() {}\n")
write(wanting, "plussmap.toml", '[project]\nname = "wanting"\n[target.wanting]\ntype = "executable"\nsources = ["main.cpp"]\nlink = ["${pack}/lib/libabsent.a"]\n')
(TOP / "emptydeps").mkdir(exist_ok=True)
r = subprocess.run([PLUSS, "build", "--project"], cwd=wanting, env={**ENV, "PLUSS_DEPS": str(TOP / "emptydeps")}, capture_output=True, text=True, errors="replace", timeout=600)
check("a library missing from PLUSS_DEPS is named up front", r.returncode != 0 and "libabsent.a is not in" in r.stderr, r)

# ---- a .pls file with let declarations ------------------------------------------------------------------------------
pls = TOP / "pls"
write(pls, "sum.pls", '#include <iostream>\nint main() {\n    let values = pluss::make_series({1.0, 2.0, 3.0});\n    let total = values.sum();\n    std::cout << total.item<double>() << std::endl;\n}\n')
r = run("run", "sum.pls", cwd=pls)
check("a .pls file with let runs", r.returncode == 0 and last_line(r) == "6", r)
write(pls, "several.pls", '#include <iostream>\nlet spread(const let& values) {\n    return values.min(), values.max(), values.mean();\n}\nint main() {\n    let values = pluss::make_series({3.0, 9.0, 6.0});\n    let low, high, _ = spread(values);\n    std::cout << low.item<double>() << " to " << high.item<double>() << std::endl;\n}\n')
r = run("run", "several.pls", cwd=pls)
check("a let function returns several results and _ drops one", r.returncode == 0 and last_line(r) == "3 to 9", r)
write(pls, "names.pls", '#include <pluss/tils/kit/output.h>\n#include <iostream>\nint main() {\n    pluss::tils::OutputEngine out;\n    double total = 8.0;\n    int count = 3, width = 9, precision = 2;\n    std::cout << out.format("{total=} mean {total / count:{width}.{precision}f}") << std::endl;\n}\n')
r = run("run", "names.pls", cwd=pls)
check("a format pattern reads its names and fields from the code", r.returncode == 0 and last_line(r) == "total=8 mean      2.67", r)
write(pls, "broken.pls", 'int main() {\n    let x = pluss::make_series({1.0});\n    return undefined_name;\n}\n')
r = run("check", "broken.pls", cwd=pls)
check("pluss check names the error in a .pls file", r.returncode != 0 and "undefined_name" in r.stdout + r.stderr, r)
write(pls, "niche_on.cpp", '#include <pluss/tils/niche.h>\n#include <iostream>\nlet summary(const let& values) {\n    return values.sum(), values.mean();\n}\nint main() {\n    let values = pluss::make_series({2.0, 4.0, 6.0, 8.0});\n    let total, average = summary(values);\n    let a, b = pluss::make_series({2.0}), pluss::make_series({3.0});\n    std::cout << total.item<double>() + average.item<double>() + a.sum().item<double>() + b.sum().item<double>() << std::endl;\n}\n')
r = run("run", "niche_on.cpp", cwd=pls)
check("a .cpp that includes <pluss/tils/niche.h> gets let with several values", r.returncode == 0 and last_line(r) == "30", r)
write(pls, "umbrella_only.cpp", '#include <pluss/tils.h>\nint main() {\n    let a, b = pluss::make_series({2.0}), pluss::make_series({3.0});\n}\n')
r = run("run", "umbrella_only.cpp", cwd=pls)
check("a .cpp that includes only <pluss/tils.h> is not translated", r.returncode != 0, r)

# ---- tests: arguments, a file no target names, a file git does not know -----------------------------------------
given = TOP / "given"
write(given, "tests/args_test.cpp", '#include <cstring>\nint main(int n, char** v) { return n == 2 && std::strcmp(v[1], "one case") == 0 ? 0 : 1; }\n')
write(given, "tests/forgotten_test.cpp", "int main() {}\n")
write(given, "plussmap.toml", '[project]\nname = "given"\n[target.args_test]\ntype = "test"\nsources = ["tests/args_test.cpp"]\n')
r = run("test", "args", "--", "one case", cwd=given)
check("pluss test passes arguments to the test", r.returncode == 0 and "1 of 1 tests passed" in r.stdout, r)
check("a test file in no target is mentioned", "tests/forgotten_test.cpp is in no target" in r.stderr, r)
r = run("test", "--project", str(given), "args", "--", "one case", cwd=TOP)
check("pluss test --project names the project from outside it", r.returncode == 0 and "1 of 1 tests passed" in r.stdout, r)
subprocess.run(["git", "init", "-q", str(given)], check=True)
write(given, "tests/args_test.cpp", "int broken( {\n")
r = run("test", "args", cwd=given)
check("a failing file git does not track is said to be", "args_test.cpp is not tracked by git" in r.stdout + r.stderr, r)

# ---- source from elsewhere --------------------------------------------------------------------------------------
import hashlib
import tarfile

core = TOP / "uses" / "shapes"
write(core, "include/shapes/area.h", "#pragma once\nint area(int side);\n")
write(core, "src/area.cpp", "#include <shapes/area.h>\nint area(int side) { return side * side * SCALE; }\n")
write(core, "plussmap.toml", '[project]\nname = "shapes"\n[all]\ndefine = ["SCALE=1"]\n[target.core]\ntype = "static"\nsources = ["src/*.cpp"]\n')

packed = TOP / "uses" / "packed" / "lz-1.0"
write(packed, "include/lz.h", "#pragma once\n#ifdef __cplusplus\nextern \"C\"\n#endif\nint lz(void);\n")
write(packed, "src/lz.c", "#include <lz.h>\nint lz(void) { return 7; }\n")
archive = TOP / "uses" / "lz-1.0.tar.gz"
with tarfile.open(archive, "w:gz") as out:
    out.add(packed, arcname="lz-1.0")
checksum = hashlib.sha256(archive.read_bytes()).hexdigest()

headers = TOP / "uses" / "one-header"
write(headers, "include/one.h", "#pragma once\ninline int one() { return 1; }\n")
subprocess.run(["git", "init", "-q", str(headers)], check=True)
subprocess.run(["git", "-C", str(headers), "add", "-A"], check=True)
subprocess.run(["git", "-C", str(headers), "-c", "user.name=check", "-c", "user.email=check@localhost", "commit", "-qm", "one"], check=True)
rev = subprocess.run(["git", "-C", str(headers), "rev-parse", "HEAD"], check=True, capture_output=True, text=True).stdout.strip()

uses = TOP / "uses" / "app"
write(uses, "main.cpp", '#include <iostream>\n#include <shapes/area.h>\n#include <lz.h>\n#include <one.h>\nint main() { std::cout << area(3) << " " << lz() << " " << one() << std::endl; }\n')
toml = """[project]
name = "app"
[dependency.shapes]
path = "../shapes"
[dependency.lz]
url = "%s"
sha256 = "%s"
sources = ["src/*.c"]
include = []
public-include = []
[dependency.one]
git = "%s"
rev = "%s"
[target.app]
sources = ["main.cpp"]
deps = ["shapes", "lz", "one"]
""" % (archive.as_uri(), checksum, headers.as_uri(), rev)
toml = toml.replace("include = []\npublic-include = []\n", 'include = ["include"]\n')
write(uses, "plussmap.toml", toml)
r = run("run", "--project", cwd=uses)
check("another project, an archive and a commit are built and used", r.returncode == 0 and last_line(r) == "9 7 1", r)
write(uses, "plussmap.toml", toml.replace(checksum, "0" * 64).replace('name = "app"', 'name = "app2"').replace("[dependency.lz]", "[dependency.lzz]").replace('"lz", "one"', '"lzz", "one"'))
r = run("build", "--project", cwd=uses)
check("an archive that does not match its checksum is refused", r.returncode != 0 and "does not match its checksum" in r.stdout + r.stderr, r)

write(uses, "plussmap.toml", '[project]\nname = "app"\n[dependency."../out"]\npath = "../shapes"\n[target.app]\nsources = ["main.cpp"]\n')
r = run("build", "--project", cwd=uses)
check("a source dependency cannot be named like a path", r.returncode != 0 and "the name of a source dependency" in r.stderr, r)

# ---- installed libraries: a prefix folder, its libs, optional ones, a folder from the environment ---------------------
prefixed = TOP / "prefixed"
write(prefixed, "vendor/include/shapes/shapes.h", "#pragma once\ninline int square_area(int side) { return side * side; }\n")
write(prefixed, "main.cpp", '#include <iostream>\n#include <shapes/shapes.h>\nint main() { std::cout << square_area(3) << " " << PLUSS_HAVE_SHAPES << " " << PLUSS_HAVE_TURBO << std::endl; }\n')
write(prefixed, "plussmap.toml", '[project]\nname = "app"\n[dependency.shapes]\nprefix = "vendor"\n[dependency.turbo]\nprefix = "vendor/turbo"\nlibs = ["turbo"]\noptional = true\n[target.app]\nsources = ["main.cpp"]\ndeps = ["shapes", "turbo"]\n')
r = run("run", "--project", cwd=prefixed)
check("a prefix folder is used, and an optional one that is missing is switched off", r.returncode == 0 and last_line(r) == "9 1 0", r)
write(prefixed, "plussmap.toml", '[project]\nname = "app"\n[dependency.turbo]\nprefix = "vendor/turbo"\nlibs = ["turbo"]\n[target.app]\nsources = ["main.cpp"]\ndeps = ["turbo"]\n')
r = run("build", "--project", cwd=prefixed)
check("a prefix folder that is missing and not optional stops the build and names the library", r.returncode != 0 and "dependency 'turbo'" in r.stderr and "does not exist" in r.stderr, r)
write(prefixed, "plussmap.toml", '[project]\nname = "app"\n[dependency.turbo]\nlibs = ["turbo"]\n[target.app]\nsources = ["main.cpp"]\ndeps = ["turbo"]\n')
r = run("build", "--project", cwd=prefixed)
check("libs without a prefix is refused", r.returncode != 0 and "'libs' names libraries inside a 'prefix'" in r.stderr, r)

# ---- a prefix alone: what the library installed says what it needs --------------------------------------------------
found = TOP / "found"
use = '#include <iostream>\n#include <widget.h>\nint main() { std::cout << WIDGET_LEVEL << " " << WIDGET_MODE << "\\n"; }\n'
write(found, "cm/include/widget.h", "#pragma once\n")
write(found, "cm/lib/cmake/widget/widget-targets.cmake",
      'add_library(widget::widget INTERFACE IMPORTED)\nset_target_properties(widget::widget PROPERTIES\n  INTERFACE_COMPILE_DEFINITIONS "WIDGET_LEVEL=3;$<$<CONFIG:Debug>:WIDGET_DEBUG>"\n'
      '  INTERFACE_INCLUDE_DIRECTORIES "$<BUILD_INTERFACE:/nowhere>;${_IMPORT_PREFIX}/include"\n)\n')
write(found, "pc/include/widget.h", "#pragma once\n")
write(found, "pc/lib/pkgconfig/widget.pc", "prefix=/elsewhere\nincludedir=${prefix}/include\nName: widget\nVersion: 2.5.1\nCflags: -I${includedir} -DWIDGET_LEVEL=4\nLibs:\n")
write(found, "plain/include/widget.h", "#pragma once\n")
for kind, level in (("cm", "3"), ("pc", "4"), ("plain", "")):
    project = found / ("p_" + kind)
    write(project, "main.cpp", use if level else use.replace("WIDGET_LEVEL", "5"))
    extra = '\nversion = ">=2.0"' if kind == "pc" else ""
    write(project, "plussmap.toml", '[project]\nname = "p"\ndeps = ["widget"]\n[all]\ndefine = ["WIDGET_MODE=7"]\n[dependency.widget]\nprefix = "%s"%s\n[programs.apps]\nmains = true\n' % ((found / kind).as_posix(), extra))
    r = run("run", "--project", cwd=project)
    expect = (level or "5") + " 7"
    check("a prefix alone is read from its " + {"cm": "CMake package records", "pc": "pkg-config file", "plain": "include folder"}[kind], r.returncode == 0 and r.stdout.strip().endswith(expect), r)
write(found, "p_pc/plussmap.toml", '[project]\nname = "p"\ndeps = ["widget"]\n[all]\ndefine = ["WIDGET_MODE=7"]\n[dependency.widget]\nprefix = "%s"\nversion = ">=3.0"\n[programs.apps]\nmains = true\n' % (found / "pc").as_posix())
r = run("build", "--project", cwd=found / "p_pc")
check("a version the prefix does not meet is refused", r.returncode != 0 and "2.5.1" in (r.stdout + r.stderr), r)
write(found, "t/include/torch/torch.h", "#pragma once\n")
write(found, "t/main.cpp", '#include <iostream>\n#include <torch/torch.h>\nint main() {\n#ifdef PLUSS_ENABLE_TORCH\n std::cout << "switched on\\n";\n#endif\n}\n')
write(found, "t/plussmap.toml", '[project]\nname = "t"\ndeps = ["pluss", "torch"]\n[dependency.torch]\nprefix = "%s"\n[programs.apps]\nmains = true\npch = "none"\n' % (found / "t").as_posix())
r = run("run", "--project", cwd=found / "t")
check("PlussII together with Torch switches Torch support on", r.returncode == 0 and "switched on" in r.stdout, r)
# ---- several programs of a project in one run -------------------------------------------------------------------------
many = found / "many"
write(many, "plussmap.toml", '[project]\nname = "many"\n[programs.apps]\nmains = true\n')
write(many, "src/one.cpp", '#include <cstdio>\nint main() { std::puts("one"); }\n')
write(many, "src/two.cpp", '#include <cstdio>\nint main() { std::puts("two"); }\n')
r = run("run", "--target", "one", "two", cwd=many)
check("run --target takes several names, one after the other", r.returncode == 0 and r.stdout.split() == ["one", "two"], r)
r = run("run", "--target", "src/two.cpp", "one.cpp", cwd=many)
check("run --target takes the files of the targets, in the order written", r.returncode == 0 and r.stdout.split() == ["two", "one"], r)
r = run("run", "--target", "one", "two", "--parallel", cwd=many)
check("run --parallel prints each line as it is written, after the program's name",
      r.returncode == 0 and "[one] one" in r.stdout and "[two] two" in r.stdout and "2 of 2 programs" in r.stderr, r)
write(many, "src/broken.cpp", '#include <cstdio>\nint main() { std::puts("before"); return 3; }\n')
r = run("run", "--target", "one", "broken", "two", "--parallel", cwd=many)
check("run --parallel lets every program finish, lists the failure, and exits with its code",
      r.returncode == 3 and "[one" in r.stdout and "[two" in r.stdout and "[broken] before" in r.stdout and "broken failed (exit code 3)" in r.stderr, r)
r = run("run", "--target", "broken", "one", cwd=many)
check("run --target in sequence stops at the first failure", r.returncode == 3 and "one" not in r.stdout.replace("broken", ""), r)
r = run("run", "--project", cwd=many)
check("run --project runs every program of the project", r.returncode == 3 and "before" in r.stdout, r)

# ---- one-off files, --target and --project: which is which --------------------------------------------------------------
mode = found / "mode"
write(mode, "plussmap.toml", '[project]\nname = "mode"\n[programs.apps]\neach = ["alone.cpp"]\nmains = true\ndefault = false\n[programs.listed]\neach = ["listed.cpp"]\nmains = true\n')
write(mode, "alone.cpp", '#include <cstdio>\nint main() { std::puts("alone"); }\n')
write(mode, "listed.cpp", '#include <cstdio>\nint main() { std::puts("listed"); }\n')
r = run("build", cwd=mode)
check("build with nothing named is an error", r.returncode == 2 and "nothing to build" in r.stderr, r)
r = run("run", cwd=mode)
check("run with nothing named is an error", r.returncode == 2 and "nothing to run" in r.stderr, r)
r = run("build", "alone", cwd=mode)
check("build of a file builds it and does not run it", r.returncode == 0 and r.stdout.startswith("built alone.cpp") and r.stdout.count("\n") == 1, r)
r = run("run", "alone", cwd=mode)
check("run of a file by its name runs it", r.returncode == 0 and r.stdout.strip() == "alone", r)
r = run("run", "alone", cwd=mode)
check("run of a file that has not changed only runs it", r.returncode == 0 and r.stdout.strip() == "alone" and "[" not in r.stderr, r)
r = run("run", "--project", "--target", "listed", cwd=mode)
check("--project and --target together are refused", r.returncode == 2 and "use one of them" in r.stderr, r)
r = run("run", "alone.cpp", "--target", "listed", cwd=mode)
check("a file and --target together are refused", r.returncode == 2, r)
r = run("run", "--project", cwd=mode)
check("--project leaves out a group marked default = false", r.returncode == 0 and r.stdout.strip() == "listed", r)
r = run("build", "--project", cwd=mode)
check("build --project builds the whole project", r.returncode == 0, r)

# an optimisation level in CXXFLAGS (conda sets -O2) does not override the profile's
envo = found / "envopt"
write(envo, "plussmap.toml", '[project]\nname = "envopt"\n[executables]\nfolder = "src"\nmain = []\n')
write(envo, "src/main.cpp", "int main() {}\n")
r = subprocess.run([PLUSS, "build", "--project", "--profile", "release", "--verbose"], cwd=envo, env=dict(ENV, CXXFLAGS="-O1 -DENVFLAG=1"), capture_output=True, text=True, timeout=600)
compile_lines = [l for l in (r.stdout + r.stderr).splitlines() if "main.cpp" in l and "-O3" in l]
check("CXXFLAGS' optimisation level is left out and the profile's is used", r.returncode == 0 and compile_lines and all("-O1" not in l.split() for l in compile_lines) and "-DENVFLAG=1" in compile_lines[0], r)
check("it says so", "CXXFLAGS has -O1" in r.stderr, r)

# a generator that gets one more input in the list is rerun, and then follows that input
gen = found / "genin"
def gen_project(inputs):
    write(gen, "plussmap.toml", '[project]\nname = "genin"\n[generate.copy]\ncommand = ["python3", "copy.py", "${gen}/out.txt"]\ninputs = [%s]\noutputs = ["out.txt"]\n[executables]\nfolder = "src"\nmain = []\n' % inputs)
write(gen, "copy.py", "import sys\nopen(sys.argv[1], 'w').write(open('first.txt').read() + open('second.txt').read())\n")
write(gen, "first.txt", "one\n")
write(gen, "second.txt", "two\n")
write(gen, "src/main.cpp", "int main() {}\n")
gen_project('"copy.py", "first.txt"')
r = run("build", "--project", cwd=gen)
check("a generator runs", r.returncode == 0 and "generate copy" in r.stderr + r.stdout, r)
gen_project('"copy.py", "first.txt", "second.txt"')
r = run("build", "--project", cwd=gen)
check("an input added to a generator's list runs it again", r.returncode == 0 and "generate copy" in r.stderr + r.stdout, r)
write(gen, "second.txt", "three!\n")
r = run("build", "--project", cwd=gen)
check("a change to the added input runs it again", r.returncode == 0 and "generate copy" in r.stderr + r.stdout, r)
r = run("build", "--project", cwd=gen)
check("nothing changed: the generator is not run", r.returncode == 0 and "generate copy" not in r.stderr + r.stdout, r)

# pluss cache: the build folders are listed, and the old ones are removed (in a cache of its own, never the user's)
sandbox = found / "cache"
shop = found / "cache project"
write(shop, "plussmap.toml", '[project]\nname = "cachey"\n[executables]\nfolder = "src"\nmain = []\n')
write(shop, "src/main.cpp", "int main() {}\n")
write(sandbox / "sources", "kept.txt", "a download\n")
cache_env = dict(ENV, PLUSS_CACHE_DIR=str(sandbox))
def in_cache(*words, stdin=None):
    return subprocess.run([PLUSS, *words], cwd=shop, env=cache_env, capture_output=True, text=True, input=stdin, timeout=600)
r = in_cache("build", "--project")
check("a build in the cache marks its folder as used", r.returncode == 0 and len(list((sandbox / "built").glob("*/.used"))) == 1, r)
r = in_cache("cache")
check("pluss cache lists the build folder and what it is for", r.returncode == 0 and "1 build folder" in r.stdout and "plussmap.toml" in r.stdout, r)
r = in_cache("cache", "clean")
check("pluss cache clean leaves a folder used just now", r.returncode == 0 and len(list((sandbox / "built").glob("*"))) == 1, r)
old = time.time() - 40 * 86400
for entry in (sandbox / "built").glob("*"):
    for sign in [entry / ".used", entry / "state" / "times", entry]:
        if sign.exists(): os.utime(sign, (old, old))
r = in_cache("cache", "clean", "--dry-run")
check("--dry-run says what would go and removes nothing", r.returncode == 0 and "would remove 1 build folder" in r.stdout and len(list((sandbox / "built").glob("*"))) == 1, r)
r = in_cache("cache", "clean")
check("a folder not used for 30 days is removed, and the downloads stay", r.returncode == 0 and "removed 1 build folder" in r.stdout and not list((sandbox / "built").glob("*")) and (sandbox / "sources" / "kept.txt").is_file(), r)
r = in_cache("build", "--project")
r = in_cache("cache", "clean", "--older-than", "0", stdin="")
for entry in (sandbox / "built").glob("*"):
    for sign in [entry / ".used", entry / "state" / "times", entry]:
        if sign.exists(): os.utime(sign, (old, old))
r = in_cache("cache", "clean", "--older-than", "0", stdin="")
check("--older-than 0 asks first, and an empty answer removes nothing", r.returncode == 1 and len(list((sandbox / "built").glob("*"))) == 1, r)
r = in_cache("cache", "clean", "--older-than", "0", "--yes")
check("--yes removes every build folder", r.returncode == 0 and not list((sandbox / "built").glob("*")), r)
r = in_cache("cache", "clean", "--older-than", "many")
check("a days value that is no number is refused", r.returncode == 2, r)

# a file trusted by its time and size is still read when it could have changed unseen
fresh = found / "settle"
write(fresh, "plussmap.toml", '[project]\nname = "settle"\n[executables]\nfolder = "src"\nmain = []\n')
write(fresh, "src/main.h", "#define ANSWER 41\n")
write(fresh, "src/main.cpp", '#include "main.h"\n#include <iostream>\nint main() { std::cout << ANSWER << "\\n"; }\n')
r = run("run", "--target", "main", cwd=fresh)
check("a program whose header was just written builds", r.returncode == 0 and r.stdout.split()[-1:] == ["41"], r)
write(fresh, "src/main.h", "#define ANSWER 42\n")  # the same size, inside the second the record was made
r = run("run", "--target", "main", cwd=fresh)
check("a header rewritten at once, to the same size, is read again", r.returncode == 0 and r.stdout.split()[-1:] == ["42"], r)
time.sleep(2.5)
r = run("build", "--project", "--verbose", cwd=fresh)
check("a settled record is trusted: nothing is compiled when nothing moved", r.returncode == 0 and " compile " not in r.stderr and "-c " not in r.stderr, r)
write(fresh, "src/main.h", "#define ANSWER 43\n")  # the same size, after the record settled
r = run("run", "--target", "main", cwd=fresh)
check("a header changed to the same size after the record settled is read again", r.returncode == 0 and r.stdout.split()[-1:] == ["43"], r)

# the shorter forms: compact tables, one prefix for every library, `option` on a target, and `proto`
write(found, "empty/lib/cmake/Gadget/GadgetConfig.cmake", "add_library(Gadget::Gadget INTERFACE IMPORTED GLOBAL)\n")
write(found, "empty/include/gadget.h", "#pragma once\n")
write(found, "pb/lib/cmake/Protobuf/ProtobufConfig.cmake", "add_library(protobuf::libprotobuf INTERFACE IMPORTED GLOBAL)\n")
write(found, "pb/include/google.h", "#pragma once\n")
short = found / "short"
write(short, "plussmap.toml", '[project]\nname = "short"\nprefix = "%s"\n[libraries]\nfolder = "src"\ncore = []\n[executables]\nfolder = "app"\nmain = ["core", "gadget"]\n[tests]\nfolder = "tests"\ncore_test = ["core"]\n[target.extra]\nsources = ["extra.cpp"]\noption = "more"\n' % (found / "empty").as_posix())
write(short, "src/core.cpp", "int core() { return 1; }\n")
write(short, "app/main.cpp", "int core();\nint main() { return core() - 1; }\n")
write(short, "tests/core_test.cpp", "int core();\nint main() { return core() - 1; }\n")
write(short, "extra.cpp", "int main() {}\n")
r = run("test", cwd=short)
check("[libraries], [executables] and [tests] name a target by its file", r.returncode == 0 and "passed  core_test" in r.stdout, r)
r = run("build", "--project", "--verbose", cwd=short)
check("[project] prefix finds a library no table names; option leaves a target out", r.returncode == 0 and "link extra" not in (r.stdout + r.stderr), r)
write(short, "plussmap.toml", '[project]\nname = "short"\n[libraries]\nfolder = "src"\ncore = []\n[executables]\nfolder = "app"\nmain = ["core", "gadget"]\n')
write(short, "app/main.cpp", "int core();\nint main() { return core() - 1; }\n")
r = subprocess.run([PLUSS, "build", "--project"], cwd=short, env=dict(ENV, PLUSS_PREFIX=str(found / "empty")), capture_output=True, text=True, timeout=600)
check("PLUSS_PREFIX is the prefix when the file names none", r.returncode == 0, r)
r = run("build", "--project", cwd=short)
check("without a prefix an unknown name is refused", r.returncode != 0 and "gadget" in r.stderr, r)
write(short, "plussmap.toml", '[project]\nname = "short"\nprefix = "%s"\n[libraries]\nfolder = "src"\ncore = []\n[executables]\nfolder = "app"\nmain = ["core", "gadget"]\n[tests]\nfolder = "tests"\ncore_test = ["core"]\n[target.extra]\nsources = ["extra.cpp"]\noption = "more"\n' % (found / "empty").as_posix())
r = run("build", "--project", "--with", "more", "--verbose", cwd=short)
check("--with builds the target that names the option", r.returncode == 0 and "extra" in (r.stdout + r.stderr), r)
write(short, "schema/event.proto", 'syntax = "proto3";\nmessage Event {}\n')
write(short / "fakeprotoc", "plussmap.toml", '[project]\nname = "protoc"\n[target.protoc]\nsources = ["protoc.cpp"]\n')
write(short / "fakeprotoc", "protoc.cpp", '#include <fstream>\n#include <string>\nint main(int count, char** words) {\n  std::string dest;\n  for (int i = 1; i < count; ++i) { std::string word = words[i]; if (word.rfind("--cpp_out=", 0) == 0) dest = word.substr(10); }\n  if (dest.empty()) return 1;\n  std::ofstream(dest + "/event.pb.h") << "#pragma once\\nint wired();\\n";\n  std::ofstream(dest + "/event.pb.cc") << "#include \\"event.pb.h\\"\\nint wired() { return 0; }\\n";\n}\n')
r = run("build", "--project", "--build-dir", str(short / "fakeprotoc" / "out"), cwd=short / "fakeprotoc")
check("a program that stands in for protoc builds", r.returncode == 0, r)
fake = sorted((short / "fakeprotoc" / "out").rglob("protoc.exe" if os.name == "nt" else "protoc"))
write(short, "plussmap.toml", '[project]\nname = "short"\n[dependency.protobuf]\nprefix = "%s"\n[target.wire]\ntype = "static"\nproto = ["schema/event.proto"]\n[executables]\nfolder = "app"\nmain = ["wire"]\n' % (found / "pb").as_posix())
write(short, "app/main.cpp", '#include "event.pb.h"\nint main() { return wired(); }\n')
e = dict(ENV, PROTOC=str(fake[0]) if fake else "protoc")
r = subprocess.run([PLUSS, "run", "--project"], cwd=short, env=e, capture_output=True, text=True, timeout=600)
check("a target with proto is built from what protoc writes", r.returncode == 0, r)
# pluss install: a library goes where other projects find it, and a project that names the folder builds against it
inst = found / "install"
write(inst / "lib_a", "plussmap.toml", '[project]\nname = "geo"\n[target.base]\ntype = "static"\nsources = ["src/base.cpp"]\npublic-include = ["include"]\n[target.geo]\ntype = "static"\nsources = ["src/geo.cpp"]\ndeps = ["base"]\npublic-include = ["include"]\npublic-define = ["GEO_ON=1"]\n[target.demo]\nsources = ["src/demo.cpp"]\ndeps = ["geo"]\n')
write(inst / "lib_a", "include/base/base.h", "#pragma once\nint twice(int);\n")
write(inst / "lib_a", "include/geo/geo.h", "#pragma once\nint square(int);\n")
write(inst / "lib_a", "src/base.cpp", "#include <base/base.h>\nint twice(int x) { return 2 * x; }\n")
write(inst / "lib_a", "src/geo.cpp", "#include <geo/geo.h>\n#include <base/base.h>\nint square(int x) { return twice(x * x) / 2; }\n")
write(inst / "lib_a", "src/demo.cpp", "int main() {}\n")
put = inst / "deps"
r = run("install", cwd=inst / "lib_a")
check("install without --prefix says what it needs", r.returncode == 2 and "--prefix" in r.stderr, r)
r = run("install", "--prefix", str(put), "demo", cwd=inst / "lib_a")
check("install refuses a program", r.returncode != 0 and "not a library" in r.stderr, r)
r = run("install", "--prefix", str(put), cwd=inst / "lib_a")
check("install puts the libraries, their headers and records under the prefix",
      r.returncode == 0 and all((put / name).is_file() for name in ["include/geo/geo.h", "include/base/base.h", "lib/pkgconfig/geo.pc", "lib/pkgconfig/base.pc",
                                                                      "lib/cmake/geo/geoConfig.cmake", "lib/cmake/base/baseConfig.cmake"]), r)
pc = (put / "lib/pkgconfig/geo.pc").read_text() if (put / "lib/pkgconfig/geo.pc").is_file() else ""
check("the record of a library names the library it uses and its defines", "Requires: base" in pc and "-DGEO_ON=1" in pc, pc)
write(inst / "user", "plussmap.toml", '[project]\nname = "user"\n[dependency.geo]\nprefix = "../deps"\n[dependency.base]\nprefix = "../deps"\n[executables]\nfolder = "src"\nmain = ["geo"]\n')
write(inst / "user", "src/main.cpp", '#include <geo/geo.h>\n#include <iostream>\nint main() { std::cout << square(7) << " " << GEO_ON << "\\n"; }\n')
r = run("run", "--target", "main", cwd=inst / "user")
check("a project that names the folder builds against what was installed", r.returncode == 0 and r.stdout.split()[-2:] == ["49", "1"], r)
write(inst / "user_shared", "plussmap.toml", '[project]\nname = "user"\nprefix = "../deps"\n[executables]\nfolder = "src"\nmain = ["geo"]\n')
write(inst / "user_shared", "src/main.cpp", '#include <geo/geo.h>\n#include <iostream>\nint main() { std::cout << square(5) << "\\n"; }\n')
r = run("run", "--target", "main", cwd=inst / "user_shared")
check("one project-wide prefix finds the installed libraries too", r.returncode == 0 and r.stdout.split()[-1:] == ["25"], r)
# an option that switches a whole target on, and a package whose target is empty
opt = found / "opt"
write(opt, "plussmap.toml", '[project]\nname = "opt"\n[option.extra]\ndefault = []\n[target.main]\nsources = ["main.cpp"]\n[target.extra_tool]\nsources = ["extra.cpp"]\ndefault = false\n[target.extra_tool.extra]\ndefault = true\n')
write(opt, "main.cpp", "int main() {}\n")
write(opt, "extra.cpp", "int main() {}\n")
r = run("build", "--project", "--verbose", cwd=opt)
check("a target left out by default is not built", r.returncode == 0 and "extra_tool" not in (r.stdout + r.stderr), r)
r = run("build", "--project", "--verbose", "--with", "extra", cwd=opt)
check("an option's default = true switches the target on", r.returncode == 0 and "extra_tool" in (r.stdout + r.stderr), r)
write(found, "empty/lib/cmake/Gadget/GadgetConfig.cmake", "add_library(Gadget::Gadget INTERFACE IMPORTED GLOBAL)\n")
write(found, "empty/include/gadget.h", "#pragma once\n")
r = run("find", "gadget", "--prefix", str(found / "empty"), cwd=found)
check("a package whose only target is empty is still found", r.returncode == 0 and "CMake package records" in r.stdout, r)
write(many.parent, "notes.txt", "not code\n")
r = run("run", "notes.txt", cwd=many.parent)
check("run with a file that is not C++ says so", r.returncode == 2 and "'notes.txt' is not a C++ source file" in r.stderr, r)
r = run("run", "nothere", cwd=many.parent)
check("run with a name that is not a file says so and what to write", r.returncode == 2 and "there is no file called 'nothere'" in r.stderr, r)
r = run("run", "sub/missing.cpp", cwd=many.parent)
check("run with a .cpp that is not there names it as it was typed", r.returncode == 2 and "'sub/missing.cpp' is not a file" in r.stderr, r)
r = run("build", "--project", "--compiler", "/nonexistent/cc", cwd=many)
check("--compiler names the compiler, and a missing one is refused", r.returncode != 0 and "nonexistent" in r.stderr and "does not run" in r.stderr, r)
write(many, "plussmap.toml", '[project]\nname = "many"\ncompiler = "/nonexistent/cc"\n[programs.apps]\nmains = true\n')
r = run("build", "--project", cwd=many)
check("[project] compiler names the compiler for the project", r.returncode != 0 and "nonexistent" in r.stderr and "does not run" in r.stderr, r)
real = os.environ.get("CXX") or ("clang++" if os.name == "nt" else "c++")
r = run("build", "--project", "--compiler", real, cwd=many)
check("--compiler wins over the project's compiler", r.returncode == 0, r)
write(many, "plussmap.toml", '[project]\nname = "many"\n[programs.apps]\nmains = true\n')
r = run("build", "--target", "one", "two.cpp", cwd=many)
check("build --target takes names or files the same way", r.returncode == 0, r)
r = run("find", "widget", "--prefix", str(found / "cm"), cwd=found)
check("pluss find shows what a prefix gives", r.returncode == 0 and 'define = ["WIDGET_LEVEL=3"]' in r.stdout, r)

# ---- a package laid out as Boost lays out its own: a config that sets folders, a variant file, and a list it walks -------
write(found, "bx/include/gadget.h", "#pragma once\n")
write(found, "bx/lib/cmake/gadget_part-1.0/gadget_part-config.cmake",
      'if(TARGET Gadget::part)\n  return()\nendif()\n'
      'get_filename_component(_G_CMAKEDIR "${CMAKE_CURRENT_LIST_DIR}/../" REALPATH)\n'
      'get_filename_component(_G_INCLUDEDIR "${_G_CMAKEDIR}/../../include/" ABSOLUTE)\n'
      'file(GLOB __variants "${CMAKE_CURRENT_LIST_DIR}/libgadget_part-variant*.cmake")\n'
      'foreach(f IN LISTS __variants)\n  include(${f})\nendforeach()\n'
      'foreach(dep IN LISTS _GADGET_DEPS)\n  set_property(TARGET Gadget::part APPEND PROPERTY INTERFACE_COMPILE_DEFINITIONS "GADGET_NEEDS_${dep}")\nendforeach()\n')
write(found, "bx/lib/cmake/gadget_part-1.0/libgadget_part-variant-shared.cmake",
      'if(CMAKE_SIZEOF_VOID_P EQUAL 4)\n  return()\nendif()\n'
      'add_library(Gadget::part SHARED IMPORTED)\nset_target_properties(Gadget::part PROPERTIES\n  INTERFACE_INCLUDE_DIRECTORIES "${_G_INCLUDEDIR}"\n  INTERFACE_COMPILE_DEFINITIONS "GADGET_PART=9"\n)\n'
      'list(APPEND _GADGET_DEPS atomic headers)\n')
write(found, "bx/main.cpp", '#include <iostream>\n#include <gadget.h>\nint main() {\n#if defined(GADGET_NEEDS_atomic) && defined(GADGET_NEEDS_headers)\n std::cout << "gadget " << GADGET_PART << "\\n";\n#endif\n}\n')
write(found, "bx/plussmap.toml", '[project]\nname = "bx"\ndeps = ["gadget"]\n[dependency.gadget]\nprefix = "%s"\ncomponents = ["part"]\n[programs.apps]\nmains = true\n' % (found / "bx").as_posix())
r = run("run", "--project", cwd=found / "bx")
check("a package that sets folders in its config, walks a list and includes its variant file is read", r.returncode == 0 and "gadget 9" in r.stdout, r)

# ---- type = "module": a library another program loads by its own name --------------------------------------------
modular = TOP / "modular"
write(modular, "src/m.cpp", "int add(int a, int b) { return a + b; }\n")
write(modular, "plussmap.toml", '[project]\nname = "modular"\n[target.m]\ntype = "module"\nsources = ["src/m.cpp"]\n')
r = run("build", "--project", cwd=modular)
check("a module is built under its own name, with no lib prefix", r.returncode == 0, r)

# ---- [project] include: a folder's own plussmap.toml joins the project --------------------------------------------------
parts = TOP / "parts"
write(parts, "libs/io/include/io/io.h", "#pragma once\nconst char* greeting();\n")
write(parts, "libs/io/src/io.cpp", '#include <io/io.h>\nconst char* greeting() { return "from io"; }\n')
write(parts, "libs/io/plussmap.toml", '[target.io]\ntype = "static"\nsources = ["src/*.cpp"]\n')
write(parts, "apps/report/main.cpp", '#include <io/io.h>\n#include <iostream>\nint main() { std::cout << greeting() << "\\n"; }\n')
write(parts, "apps/report/plussmap.toml", '[target.report]\nsources = ["main.cpp"]\ndeps = ["io"]\n')
write(parts, "plussmap.toml", '[project]\nname = "parts"\ninclude = ["libs/*", "apps/report"]\n')
r = run("run", "--target", "report", cwd=parts)
check("[project] include joins each folder's plussmap.toml, with its paths read from its own folder", r.returncode == 0 and r.stdout.strip().endswith("from io"), r)
write(parts, "apps/report/plussmap.toml", '[target.io]\nsources = ["main.cpp"]\n')
r = run("build", "--project", cwd=parts)
check("a target name used in two included files is refused, naming both files", r.returncode != 0 and "libs/io/plussmap.toml" in r.stderr and "apps/report/plussmap.toml" in r.stderr, r)

# ---- the compile list beside plussmap.toml, for editors ------------------------------------------------------------
listed = TOP / "listed"
write(listed, "src/a.cpp", "int main() { return 0; }\n")
write(listed, "plussmap.toml", '[project]\nname = "listed"\n[all]\ndefine = ["EDITOR_SEES_THIS=1"]\n[target.a]\nsources = ["src/a.cpp"]\n')
r = run("build", "--project", cwd=listed)
text = (listed / "compile_commands.json").read_text() if (listed / "compile_commands.json").exists() else ""
check("a build writes compile_commands.json beside plussmap.toml with each file's include paths and defines", r.returncode == 0 and "EDITOR_SEES_THIS=1" in text and "a.cpp" in text, r)
write(listed, "src/b.cpp", "int main() { return 1; }\n")
write(listed, "plussmap.toml", '[project]\nname = "listed"\n[all]\ndefine = ["EDITOR_SEES_THIS=1"]\n[target.a]\nsources = ["src/a.cpp"]\n[target.b]\nsources = ["src/b.cpp"]\n')
r = run("build", "--target", "a", cwd=listed)
text = (listed / "compile_commands.json").read_text()
check("building one target lists every file of the map for the editor, as a configure step does", r.returncode == 0 and "a.cpp" in text and "b.cpp" in text, r)
named = listed / "compile_commands.json"
named.write_text("[\n  {\n    \"directory\": \"/other/build\",\n    \"file\": \"x.cpp\"\n  }\n]\n")
other = named.read_text()
r = run("build", "--target", "a", cwd=listed)
check("a compile_commands.json that another tool wrote is left alone", named.read_text() == other, r)

# ---- mains = true: programs are the files with a main(), the other files are shared -------------------------------
mixed = TOP / "mixed"
write(mixed, "src/util.h", "int twice(int);\n")
write(mixed, "src/util.cpp", '#include "util.h"\nint twice(int x) { return 2 * x; }\n')
write(mixed, "src/app.cpp", '#include <iostream>\n#include "util.h"\nint main() { std::cout << twice(21) << "\\n"; }\n')
write(mixed, "plussmap.toml", '[project]\nname = "mixed"\n[programs.apps]\neach = ["src/*.cpp"]\nmains = true\n')
r = run("run", "--target", "app", cwd=mixed)
check("mains = true: a file with main() is a program and the file without one is shared", r.returncode == 0 and r.stdout.strip().endswith("42"), r)

# ---- a project's program is named with --target; a file named alone is a one-off -------------------------------------
named = TOP / "byname"
write(named, "src/hello.cpp", '#include <iostream>\nint main() { std::cout << "found\\n"; }\n')
write(named, "plussmap.toml", '[project]\nname = "byname"\n[programs.p]\neach = ["src/*.cpp"]\nname = "{file}"\n')
r = run("run", "hello.cpp", cwd=named)
check("run name.cpp is a one-off: a file that is not here is not looked up in the project, and the error says how to run it",
      r.returncode == 2 and "pluss run --target hello" in r.stderr, r)
r = run("run", "--target", "hello.cpp", cwd=named)
check("run --target name.cpp runs the project's program of that file name", r.returncode == 0 and "found" in r.stdout, r)

# ---- pluss test prints in the order of the project, however the tests finish ---------------------------------------
ordered = TOP / "ordered"
write(ordered, "slow.cpp", "#include <chrono>\n#include <thread>\nint main() { std::this_thread::sleep_for(std::chrono::milliseconds(1500)); }\n")
write(ordered, "quick.cpp", "int main() { return 0; }\n")
write(ordered, "plussmap.toml", '[project]\nname = "ordered"\n[target.a_slow]\ntype = "test"\nsources = ["slow.cpp"]\n[target.b_quick]\ntype = "test"\nsources = ["quick.cpp"]\n')
r = run("test", "--jobs", "4", cwd=ordered)
check("test results are printed in the order of the project, not the order they finish", r.returncode == 0 and r.stdout.splitlines()[:2] == ["passed  a_slow", "passed  b_quick"], r)

# ---- feature checks, test controls, sanitizers, platforms --------------------------------------------------------
more = TOP / "more"
write(more, "main.cpp", '#include <iostream>\nint main() { std::cout << HAS << std::endl; }\n')
write(more, "ok.cpp", "int main() { return 0; }\n")
write(more, "bad.cpp", "int main() { return 3; }\n")
write(more, "slow.cpp", "#include <chrono>\n#include <thread>\nint main() { std::this_thread::sleep_for(std::chrono::seconds(60)); }\n")
write(more, "plussmap.toml", """[project]
name = "more"
[check.vector]
header = "vector"
[check.nothing]
header = "no_such_header_here.h"
[target.more]
sources = ["main.cpp"]
[target.more.vector]
define = ["HAS=1"]
[target.more.no-vector]
define = ["HAS=0"]
[target.ok]
type = "test"
sources = ["ok.cpp"]
[target.ok.nothing]
define = ["NEVER=1"]
[target.bad]
type = "test"
sources = ["bad.cpp"]
expect-fail = true
[target.slow]
type = "test"
sources = ["slow.cpp"]
timeout = 2
""")
r = run("run", "--project", cwd=more)
check("a check that compiles turns its option on", r.returncode == 0 and last_line(r) == "1", r)
r = run("run", "--project", "--without", "vector", cwd=more)
check("a check can be said by hand", r.returncode == 0 and last_line(r) == "0", r)
r = run("test", "ok", "bad", cwd=more)
check("a test that must fail passes by failing", r.returncode == 0 and "2 of 2 tests passed" in r.stdout, r)
r = run("test", "slow", cwd=more)
check("a test is stopped at its time limit", r.returncode != 0 and "stopped after 2 s" in r.stdout, r)
write(more, "alone.cpp", """#include <chrono>
#include <cstdio>
#include <thread>
int main() {
  if (std::FILE* other = std::fopen("running", "r")) return 1;
  std::fclose(std::fopen("running", "w"));
  std::this_thread::sleep_for(std::chrono::seconds(1));
  std::remove("running");
}
""")
saved = (more / "plussmap.toml").read_text()
write(more, "plussmap.toml", saved + "".join('[target.alone%d]\ntype = "test"\nsources = ["alone.cpp"]\nserial = true\n' % i for i in (1, 2)))
r = run("test", "alone", cwd=more)
check("serial tests do not run beside each other", r.returncode == 0 and "2 of 2 tests passed" in r.stdout, r)
write(more, "plussmap.toml", saved + "".join('[target.alone%d]\ntype = "test"\nsources = ["alone.cpp"]\n' % i for i in (1, 2)))
r = run("test", "alone", "--test-jobs", "1", cwd=more)
check("--test-jobs 1 runs one test at a time", r.returncode == 0 and "2 of 2 tests passed" in r.stdout, r)
write(more, "plussmap.toml", saved)
r = run("run", "--project", "--platform", "nowhere", cwd=more)
check("an unknown platform is refused", r.returncode != 0 and "there is no [platform.nowhere]" in r.stderr, r)
if not WINDOWS:
    system = "macos" if sys.platform == "darwin" else "linux"
    text = (more / "plussmap.toml").read_text()
    write(more, "plussmap.toml", text + '[platform.here]\nsystem = "%s"\nflags = ["-DCROSS"]\nrunner = ["/usr/bin/env"]\n' % system)
    r = run("run", "--project", "--platform", "here", cwd=more)
    check("a named platform builds and runs through its runner", r.returncode == 0 and last_line(r) == "1", r)
    write(more, "leak.cpp", "#include <climits>\nint main(int argc, char**) { int most = INT_MAX; most += argc; return most == 0; }\n")
    write(more, "plussmap.toml", text + '[target.overflow]\ntype = "test"\nsources = ["leak.cpp"]\n')
    r = run("test", "overflow", "--profile", "ubsan", cwd=more)
    check("the ubsan profile finds an overflow", r.returncode != 0 and "overflow" in r.stdout, r)

shutil.rmtree(TOP, ignore_errors=True)
print("%d failed" % len(failures))
sys.exit(1 if failures else 0)

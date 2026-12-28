#!/usr/bin/env python3
"""Builds a project against real installed libraries (fmt, Boost.Filesystem, NLopt, pybind11) named only by their folder.

    python tools/check_pluss_libraries.py PLUSS [--prefix name=folder ...]

The libraries are installed by the system's own way (apt, brew, vcpkg); this says where they are by default and checks that
`pluss` builds and runs a program that uses them, and that Python loads the extension it builds. Exit code 0 when all pass.
"""
import os, pathlib, shutil, subprocess, sys, tempfile

PLUSS = os.path.abspath(sys.argv[1])
given = dict(a.split("=", 1) for a in sys.argv[2:] if "=" in a and not a.startswith("--"))
for i, a in enumerate(sys.argv):
    if a == "--prefix" and i + 1 < len(sys.argv):
        k, v = sys.argv[i + 1].split("=", 1)
        given[k] = v

NAMES = ("fmt", "boost", "nlopt", "pybind11")


def default_prefix(name):
    if sys.platform.startswith("linux"):
        return "/usr"
    if sys.platform == "darwin":
        out = subprocess.run(["brew", "--prefix", name], capture_output=True, text=True)
        return out.stdout.strip()
    root = os.environ.get("VCPKG_INSTALLATION_ROOT", "C:/vcpkg")
    return root.replace("\\", "/") + "/installed/x64-windows-static-md"


prefixes = {n: given.get(n) or default_prefix(n) for n in NAMES}
TOP = pathlib.Path(tempfile.mkdtemp(prefix="pluss libs "))
failed = 0


def run(*args, cwd, env=None):
    e = dict(os.environ)
    e.pop("PLUSS_DEPS", None)
    e["PLUSS_PYTHON"] = sys.executable
    e.update(env or {})
    return subprocess.run([PLUSS, *args], cwd=cwd, capture_output=True, text=True, env=e)


def check(name, ok, result=None):
    global failed
    print(("ok    " if ok else "FAIL  ") + name, flush=True)
    if not ok:
        failed += 1
        if result is not None:
            print("      exit %s\n--- stdout\n%s\n--- stderr\n%s\n---" % (result.returncode, result.stdout[-3000:], result.stderr[-5000:]), flush=True)


for name in NAMES:
    r = run("find", name, "--prefix", prefixes[name], *(["--component", "filesystem"] if name == "boost" else []), cwd=TOP)
    print("== pluss find %s (%s)\n%s%s" % (name, prefixes[name], r.stdout[-1800:], r.stderr[-800:]), flush=True)

project = TOP / "libs"
(project / "src").mkdir(parents=True)
(project / "src" / "main.cpp").write_text('''#include <fmt/core.h>
#include <boost/filesystem.hpp>
#include <nlopt.hpp>
#include <vector>
static double f(const std::vector<double>& x, std::vector<double>&, void*) { return (x[0] - 1) * (x[0] - 1) + (x[1] - 2) * (x[1] - 2); }
int main() {
  nlopt::opt o(nlopt::LN_COBYLA, 2);
  o.set_min_objective(f, nullptr);
  o.set_xtol_rel(1e-8);
  std::vector<double> x{0, 0};
  double m = 0;
  o.optimize(x, m);
  fmt::print("exists {} ; min at {:.3f} {:.3f}\\n", boost::filesystem::exists(boost::filesystem::current_path()), x[0], x[1]);
}
''')
(project / "src" / "mod.cpp").write_text('''#include <pybind11/pybind11.h>
int add(int a, int b) { return a + b; }
PYBIND11_MODULE(mod, m) { m.def("add", &add); }
''')
(project / "plussmap.toml").write_text('''[project]
name = "libs"
deps = ["fmt", "boost", "nlopt"]

[dependency.fmt]
prefix = "%(fmt)s"
[dependency.boost]
prefix = "%(boost)s"
components = ["filesystem"]
[dependency.nlopt]
prefix = "%(nlopt)s"
[dependency.pybind11]
prefix = "%(pybind11)s"

[target.libs]
sources = ["src/main.cpp"]

[target.mod]
type = "module"
sources = ["src/mod.cpp"]
deps = ["pybind11"]
''' % prefixes)

# A Windows program finds a DLL by PATH: the libraries here are static, and Boost's and fmt's runtime is the one pluss links.
r = run("run", "--target", "libs", "--build-dir", str(TOP / "out"), cwd=project)
check("fmt, Boost.Filesystem and NLopt, each named only by its folder, build and run together", r.returncode == 0 and "min at 1.000 2.000" in r.stdout, r)

r = run("build", "mod", "--build-dir", str(TOP / "out"), cwd=project)
check("a pybind11 extension builds as type = module", r.returncode == 0, r)
if r.returncode == 0:
    folder = TOP / "out" / ("bin" if sys.platform.startswith("win") else "lib")
    code = "import sys; sys.path.insert(0, %r); import mod; assert mod.add(2, 3) == 5; print('python loaded it')" % str(folder)
    p = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True)
    check("Python loads the extension and calls it", p.returncode == 0 and "python loaded it" in p.stdout, p)

# pluss install: what it writes is read by the real pkg-config and the real CMake, not only by pluss
import shlex
made = TOP / "made with pluss"
(made / "src").mkdir(parents=True)
(made / "include" / "geo").mkdir(parents=True)
(made / "plussmap.toml").write_text('[project]\nname = "geo"\n[target.geo]\ntype = "static"\nsources = ["src/geo.cpp"]\npublic-include = ["include"]\npublic-define = ["GEO_ON=1"]\n')
(made / "include" / "geo" / "geo.h").write_text("#pragma once\nint square(int);\n")
(made / "src" / "geo.cpp").write_text("#include <geo/geo.h>\nint square(int x) { return x * x; }\n")
put = TOP / "installed here"
r = run("install", "--prefix", str(put), "--build-dir", str(TOP / "out geo"), cwd=made)
check("pluss install writes the library, its header and its records", r.returncode == 0 and (put / "lib" / "pkgconfig" / "geo.pc").is_file(), r)
user = TOP / "user of geo"
user.mkdir()
(user / "main.cpp").write_text('#include <geo/geo.h>\n#include <iostream>\nint main() { std::cout << square(6) << " " << GEO_ON << std::endl; }\n')
compiler = os.environ.get("CXX") or ("clang++" if sys.platform.startswith("win") else "c++")
pkg = shutil.which("pkg-config") or shutil.which("pkgconf")
if pkg is None:
    check("pkg-config is on this system, to read the file pluss install wrote", not os.environ.get("CI"))
    print("note  no pkg-config on this system, so the pkg-config file was not read by it")
else:
    env = dict(os.environ, PKG_CONFIG_PATH=str(put / "lib" / "pkgconfig"))
    flags = subprocess.run([pkg, "--cflags", "--libs", "geo"], capture_output=True, text=True, env=env)
    check("pkg-config reads the file pluss install wrote", flags.returncode == 0 and "geo" in flags.stdout, flags)
    exe = str(user / ("viapc.exe" if sys.platform.startswith("win") else "viapc"))
    built = subprocess.run([compiler, "-std=c++20", str(user / "main.cpp"), *shlex.split(flags.stdout, posix=not sys.platform.startswith("win")), "-o", exe], capture_output=True, text=True)
    ran = subprocess.run([exe], capture_output=True, text=True) if built.returncode == 0 else built
    check("a program compiled with what pkg-config says runs", built.returncode == 0 and ran.stdout.split() == ["36", "1"], ran)
cmake = shutil.which("cmake")
if cmake is None:
    check("cmake is on this system, to read the file pluss install wrote", not os.environ.get("CI"))
    print("note  no cmake on this system, so the CMake package file was not read by it")
else:
    (user / "CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.20)\nproject(user CXX)\nset(CMAKE_CXX_STANDARD 20)\nfind_package(geo CONFIG REQUIRED)\n"
                                         "add_executable(viacmake main.cpp)\ntarget_link_libraries(viacmake PRIVATE geo::geo)\n")
    config = [cmake, "-S", str(user), "-B", str(user / "b"), "-DCMAKE_PREFIX_PATH=" + str(put).replace("\\", "/"), "-DCMAKE_BUILD_TYPE=Release"]
    if sys.platform.startswith("win"):
        config += ["-G", "Ninja", "-DCMAKE_CXX_COMPILER=" + compiler]
    a = subprocess.run(config, capture_output=True, text=True)
    check("CMake's find_package reads the file pluss install wrote", a.returncode == 0, a)
    if a.returncode == 0:
        b = subprocess.run([cmake, "--build", str(user / "b")], capture_output=True, text=True)
        found = [f for f in (user / "b").rglob("viacmake*") if f.is_file() and f.suffix in ("", ".exe")]
        ran = subprocess.run([str(found[0])], capture_output=True, text=True) if b.returncode == 0 and found else b
        check("a program built by CMake against it runs", b.returncode == 0 and ran.stdout.split() == ["36", "1"], ran)

shutil.rmtree(TOP, ignore_errors=True)
print("%d failed" % failed)
sys.exit(1 if failed else 0)

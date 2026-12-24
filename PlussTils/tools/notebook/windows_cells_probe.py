"""Runs groups of cells in clang-repl with the PlussII DLL on Windows and says what came of each (a temporary probe)."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pluss_kernel  # noqa: E402

prefix, library = sys.argv[1], sys.argv[2]
os.environ["PLUSS_INCLUDE"] = os.path.join(prefix, "include")
os.environ["PLUSS_LIBRARY"] = library
repl = "clang-repl"
cmd = [repl, "-Xcc", "-std=c++20", "-Xcc", "-I" + os.path.join(prefix, "include"), "-Xcc", "-fms-runtime-lib=dll", "-Xcc", "-fno-threadsafe-statics",
       "-Xcc", "-w", "-Xcc", "-D_CRT_SECURE_NO_WARNINGS"]
import shlex
DEFS = ["-DPLUSSTILS_VIEW_HAVE_GTK_WEBKIT=0", "-DPLUSSTILS_VIEW_HAVE_WIN_WEBVIEW2=0", "-DPLUSSTILS_VIEW_HAVE_MAC_WEBKIT=0", "-DPLUSSTILS_VIEW_HAVE_X11_SHELL=0", "-DPLUSS_HAS_ACCELERATE=0", "-DPLUSS_HAS_CUDA=0", "-DPLUSS_HAS_MPS=0"]
variant = os.environ.get("PROBE_DEFS", "surface")
for flag in pluss_kernel.SURFACE_DEFINES + (DEFS if variant == "all" else []):
    cmd += ["-Xcc", flag]
print("variant", variant, flush=True)
head = "".join("%lib " + lib + "\n" for lib in pluss_kernel.windows_runtime_libraries()) + "%lib " + library + "\n"
PL = pluss_kernel.WINDOWS_PRELUDE + "#include <pluss/pluss.h>\n"
cases = {
    "vector of strings in the cell": '#include <iostream>\n#include <string>\n#include <vector>\nstd::vector<std::string> v;\nfor (int i = 0; i < 100; ++i) v.push_back("2024-0" + std::to_string(i));\nstd::cerr << v.size() << std::endl;\n',
    "series from a vector": PL + 'std::vector<double> d{1.0, 2.0, 3.0};\nauto s = pluss::make_series(d);\nstd::cerr << s.sum().item<double>() << std::endl;\n',
    "note from strings": PL + 'std::vector<std::string> n{"a", "bb", "this one is long enough to leave the small string buffer"};\nauto k = pluss::make_note(n);\nstd::cerr << "note made" << std::endl;\n',
    "table of one column": PL + 'std::vector<double> d{1.0, 2.0, 3.0};\npluss::table::DataFrame t({{"x", pluss::table::Shelf(pluss::make_series(d))}});\nstd::cerr << "table made" << std::endl;\n',
    "table of a note": PL + 'std::vector<std::string> n{"a", "bb", "cc"};\npluss::table::DataFrame t({{"x", pluss::table::Shelf(pluss::make_note(n))}});\nstd::cerr << "note table made" << std::endl;\n',
    "datastore list": PL + '#include <pluss/tils/kit/datastore.h>\nstd::cerr << pluss::loader::datastores().size() << std::endl;\n',
    "datastore sales": PL + '#include <pluss/tils/kit/datastore.h>\nauto d = pluss::loader::datastore("sales");\nstd::cerr << "made" << std::endl;\nauto df = d.frame();\nstd::cerr << "frame" << std::endl;\n',
}
for name, text in cases.items():
    done = subprocess.run(cmd, input=(head + text).encode(), capture_output=True, timeout=300)
    print("====", name, "exit", done.returncode, hex(done.returncode & 0xFFFFFFFF), flush=True)
    print(done.stdout.decode(errors="replace")[-600:])
    print(done.stderr.decode(errors="replace")[-900:], flush=True)

"""Runs cells through the Windows engine: exceptions in cells, an error that escapes a cell, and Stop.

    python engine_windows_test.py <engine.exe> <LLVM package's Library folder>
"""
import ctypes
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from windows_runtime_paths import runtime_libraries  # noqa: E402

engine, prefix = sys.argv[1], sys.argv[2]
compiler = os.path.join(prefix, "bin", "clang++.exe")
resource = subprocess.run([compiler, "-print-resource-dir"], capture_output=True, text=True).stdout.strip()
flags = ["-std=c++20", "-fms-runtime-lib=dll", "-fno-threadsafe-statics", "-w", "-D_CRT_SECURE_NO_WARNINGS", "-resource-dir", resource]
env = dict(os.environ)
env["PATH"] = os.path.join(prefix, "bin") + os.pathsep + env["PATH"]
head = "".join("%lib " + x + "\n" for x in runtime_libraries())
import ast  # noqa: E402

with open(os.path.join(HERE, "pluss_kernel.py"), encoding="utf-8") as handle:
    WINDOWS_PRELUDE = next(ast.literal_eval(node.value) for node in ast.parse(handle.read()).body
                           if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "WINDOWS_PRELUDE")
PRELUDE = WINDOWS_PRELUDE + '#include <iostream>\n#include <stdexcept>\n#include <string>\nint kept = 5;\nstruct Own { int n; };\n'
failures = []


def check(name, ok, text=""):
    print(("ok   " if ok else "FAIL ") + name)
    if not ok:
        failures.append(name)
        print(text[-1500:])


def run(cells, event=None, timeout=300, trace=False):
    process = subprocess.Popen([engine] + flags, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               env=dict(env, **({"PLUSS_STOP_EVENT": event} if event else {}), **({"PLUSS_ENGINE_TRACE": "1"} if trace else {})))
    return process, head + PRELUDE + "\n".join(cells) + "\n%quit\n"


CELLS = [
    'try { throw 3; } catch (int v) { std::cout << "int " << v << std::endl; }',
    'try { throw Own{7}; } catch (const Own& o) { std::cout << "own " << o.n << std::endl; }',
    'try { throw std::runtime_error("boom"); } catch (const std::exception& e) { std::cout << "base " << e.what() << std::endl; }',
    'try { throw std::runtime_error("exact"); } catch (const std::runtime_error& e) { std::cout << "exact " << e.what() << std::endl; }',
    'try { std::string("ab").at(9); } catch (const std::out_of_range& e) { std::cout << "library out_of_range" << std::endl; }',
    'try { std::string("ab").at(9); } catch (...) { std::cout << "library any" << std::endl; }',
    'try { throw 1; } catch (...) { std::cout << "any" << std::endl; }',
    'std::cout << typeid(int).name() << " " << typeid(Own).name() << std::endl;',
    'double square(double v) { return v * v * 1.5; }',
    'std::cout << square(3) << std::endl;',
]
for cell in CELLS:  # each alone, so a crash names its cell
    alone, text = run([cell])
    out, err = alone.communicate(text.encode(), timeout=300)
    print("alone:", cell[:60], "->", hex(alone.returncode & 0xFFFFFFFF), out.decode(errors="replace").strip(), err.decode(errors="replace")[-300:])

for pair in ((2, 3), (3, 3), (0, 0), (2, 2), (0, 3), (1, 1), (3, 4)):  # two cells in a row
    two, text = run([CELLS[pair[0]], CELLS[pair[1]]], trace=True)
    out, err = two.communicate(text.encode(), timeout=300)
    err = err.decode(errors="replace")
    crash = [l for l in err.splitlines() if l.startswith("crash:")]
    print("pair:", pair, "->", hex(two.returncode & 0xFFFFFFFF), out.decode(errors="replace").strip().replace("\r\n", " | "), crash[:1])
    if crash and pair == (3, 3):  # which function the crash is in
        where = int(crash[0].split(" at ")[1].split(" ")[0], 16)
        symbols = sorted((int(l.split()[1], 16), l.split(None, 2)[2]) for l in err.splitlines() if l.startswith("sym "))
        below = [x for x in symbols if x[0] <= where]
        print("crash in", [(hex(a), n) for a, n in below[-2:]], "where", hex(where))
        print("\n".join(l for l in err.splitlines() if l.startswith(("throw:", "crash:", "object base"))))

process, text = run([
    'try { throw 3; } catch (int v) { std::cout << "int " << v << std::endl; }',
    'try { throw Own{7}; } catch (const Own& o) { std::cout << "own " << o.n << std::endl; }',
    'try { throw std::runtime_error("boom"); } catch (const std::exception& e) { std::cout << "base " << e.what() << std::endl; }',
    'try { throw std::runtime_error("exact"); } catch (const std::runtime_error& e) { std::cout << "exact " << e.what() << std::endl; }',
    'try { std::string("ab").at(9); } catch (const std::out_of_range& e) { std::cout << "library out_of_range" << std::endl; }',
    'try { std::string("ab").at(9); } catch (...) { std::cout << "library any" << std::endl; }',
    'try { throw 1; } catch (...) { std::cout << "any" << std::endl; }',
    'std::cout << typeid(int).name() << " " << typeid(Own).name() << std::endl;',
    'double square(double v) { return v * v * 1.5; }',
    'std::cout << square(3) << std::endl;',
    'throw std::runtime_error("escapes");',
    'std::cout << "kept " << kept << std::endl;',
    'kept = 9;',
    'std::cout << "then " << kept << std::endl;',
])
out, err = process.communicate(text.encode(), timeout=300)
out, err = out.decode(errors="replace"), err.decode(errors="replace")
print(out)
print(err[-1500:])
for expected in ("int 3", "own 7", "base boom", "exact exact", "library out_of_range", "library any", "any", "int struct Own", "13.5", "kept 5", "then 9"):
    check("cell prints " + expected, expected in out, out + err)
check("an escaping error is reported", "escapes" in err and "<<pluss-uncaught>>" in err, err)
check("the engine exits normally", process.returncode == 0, str(process.returncode))

name = "pluss_stop_%d" % os.getpid()
kernel32 = ctypes.windll.kernel32
kernel32.CreateEventA.restype = ctypes.c_void_p
kernel32.SetEvent.argtypes = [ctypes.c_void_p]
handle = kernel32.CreateEventA(None, False, False, name.encode())
process, text = run(["kept = 11;", "volatile long long n = 0; for (;;) n = n + 1;", 'std::cout << "alive " << kept << std::endl;'], event=name)
process.stdin.write(text.encode())
process.stdin.flush()
time.sleep(10)
kernel32.SetEvent(handle)
time.sleep(5)
process.stdin.close()
try:
    out = process.stdout.read().decode(errors="replace")
    err = process.stderr.read().decode(errors="replace")
    process.wait(timeout=30)
except Exception as problem:
    process.kill()
    out, err = "", str(problem)
print(out)
print(err[-1500:])
check("Stop ends the cell and the engine goes on", "alive 11" in out and "<<pluss-interrupted>>" in err, out + err)
sys.exit(1 if failures else 0)

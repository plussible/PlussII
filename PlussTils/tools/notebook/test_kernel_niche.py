"""Checks for the kernel's handling of <pluss/tils/niche.h> that need neither Jupyter nor a C++ engine: a cell that
includes the header turns translation on for itself and every cell after it, the support code is sent once, a
cell that does not include it is left alone, and a translation error comes back as a compile error.

    python3 test_kernel_niche.py /path/to/pluss

The path is the `pluss` command to translate with. Standard checks like those of test_kernel_check.py.
"""
import os
import sys
import tempfile
import types

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
fake = types.ModuleType("ipykernel.kernelbase")
fake.Kernel = type("Kernel", (), {})
sys.modules["ipykernel"] = types.ModuleType("ipykernel")
sys.modules["ipykernel.kernelbase"] = fake
import pluss_kernel as pk

failures = []


def check(name, ok, detail=""):
    print("%-4s %s" % ("ok" if ok else "FAIL", name))
    if not ok:
        failures.append(name)
        print("     ", detail)


class Engine(pk.PlussKernel):
    """The kernel with its engine replaced by a list of what would have been sent."""

    def __init__(self, pluss):
        prefix = tempfile.mkdtemp(prefix="niche_prefix_")
        os.makedirs(os.path.join(prefix, "bin"))
        os.symlink(pluss, os.path.join(prefix, "bin", "pluss"))
        os.environ["PLUSS_PREFIX"] = prefix
        self.sent, self._niche, self._ran, self._macros, self._completer = [], False, [], {}, None

    def _run_text(self, text):
        self.sent.append(text)
        return "", ""


def main():
    pluss = os.path.abspath(sys.argv[1])
    engine = Engine(pluss)

    text, problem = engine._translated("int x = 1;\n")
    check("a cell without the include is left alone", text == "int x = 1;\n" and problem == "" and engine.sent == [], (text, problem))
    text, problem = engine._translated("let a, b = f();\n")
    check("a cell that uses let before any include is left alone", text == "let a, b = f();\n" and not engine._niche, text)

    cell = '#include <pluss/tils/niche.h>\nlet a, b = pluss::make_series({1.0}), pluss::make_series({2.0});\n'
    text, problem = engine._translated(cell)
    check("the cell that includes niche.h is translated", problem == "" and "const auto [a, b]" in text, (text, problem))
    check("the support code is sent once, before it", len(engine.sent) == 1 and "PLUSS_CLI_LETPP_PRELUDE" in engine.sent[0], engine.sent)
    check("the support code is kept for checking later cells", len(engine._ran) == 1 and engine._niche, engine._ran)
    check("the translated cell keeps every line where it was", text.count("\n") == cell.count("\n"), text)

    text, problem = engine._translated('auto s = out.format("{a} and {b:>5}");\n')
    check("a later cell is translated too, with names inside the format pattern",
          problem == "" and '"{} and {:>5}", a, b' in text, (text, problem))
    check("the support code is not sent again", len(engine.sent) == 1, engine.sent)

    text, problem = engine._translated("let a, b = ;\n")
    check("a translation error is returned as an error with a place", problem != "" and "error:" in problem and "cell:1:" in problem, (text, problem))

    # A new engine starts without the syntax: the flag is reset where the engine is started.
    source = open(os.path.join(os.path.dirname(pk.__file__), "pluss_kernel.py")).read()
    check("starting an engine turns the extra syntax off again", "self._niche = False" in source.split("def _start_engine")[1].split("def ")[0], "")

    fresh = Engine(pluss)
    text, problem = fresh._translated("// #include <pluss/tils/niche.h>\nint x;\n")
    check("a commented include does not turn it on", text.startswith("// #include") and not fresh._niche, text)

    print("%d failure(s)" % len(failures))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

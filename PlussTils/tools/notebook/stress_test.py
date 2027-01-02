"""Stress the PlussII notebook kernel the way a long working session does, on any platform.

    python3 stress_test.py [--cells 300] [--rounds 40]

It uses the kernel that `pluss kernel install` registered (set JUPYTER_DATA_DIR first to use another folder). Sections:
volume (hundreds of cells that build on each other), redefinition churn, `let` and `out.format()` in bulk, errors that
keep the session, interrupts, a crash that restarts the engine, large output, threads, large data and a table, and a
timing summary. Exit status 0 means every check passed; the slowest cells are printed at the end.
"""
import argparse
import os
import queue
import sys
import tempfile
import threading
import time

failures = []
timings = []


def check(name, ok, detail=""):
    print(("ok   " if ok else "FAIL ") + name + ("" if ok else "  -- " + str(detail)[:400]), flush=True)
    if not ok:
        failures.append(name)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cells", type=int, default=300)
    parser.add_argument("--rounds", type=int, default=40)
    parser.add_argument("--probe", action="store_true", help="run only a top-level try/catch and print everything it returns")
    args = parser.parse_args()
    from jupyter_client.manager import start_new_kernel

    work = tempfile.mkdtemp(prefix="pluss_stress_")
    km, kc = start_new_kernel(kernel_name="pluss", startup_timeout=600, cwd=work)

    def run(code, timeout=300, label=None):
        started = time.time()
        mid = kc.execute(code)
        seen = {"text": "", "err": "", "mime": [], "error": None}
        while True:
            try:
                m = kc.get_iopub_msg(timeout=timeout)
            except queue.Empty:
                check("a cell finishes within %d s" % timeout, False, code[:120])
                km.shutdown_kernel(now=True)
                report()
                sys.exit(1)
            if m["parent_header"].get("msg_id") != mid:
                continue
            t, c = m["msg_type"], m["content"]
            if t == "stream":
                seen["err" if c["name"] == "stderr" else "text"] += c["text"]
            elif t == "display_data":
                seen["mime"] += list(c["data"])
            elif t == "error":
                seen["error"] = c["evalue"]
            elif t == "status" and c["execution_state"] == "idle":
                seen["secs"] = time.time() - started
                timings.append((seen["secs"], label or code.strip().split("\n")[0][:70]))
                return seen

    def report():
        timings.sort(reverse=True)
        print("---- the slowest cells ----")
        for secs, what in timings[:8]:
            print("%8.2f s  %s" % (secs, what))
        mean = sum(t for t, _ in timings) / max(1, len(timings))
        print("%d cells, mean %.3f s each" % (len(timings), mean))
        print("%d check(s) failed" % len(failures) if failures else "all checks passed")

    section = lambda title: print("\n== " + title, flush=True)

    section("start")
    r = run("#include <pluss/pluss.h>\n#include <pluss/tils/niche.h>\n#include <thread>\n#include <future>\n#include <cmath>\n"
            "pluss::tils::OutputEngine out;", timeout=600)
    check("the headers include", r["error"] is None, r)

    if args.probe:
        for code in ("#include <pluss/pluss.h>\n#include <pluss/tils.h>\nnamespace tils = pluss::tils;",
                     "tils::parfor(50, [](std::int64_t i) { if (i == 7) throw std::runtime_error(\"iteration 7\"); });",
                     "std::cout << tils::parmap(4, [](std::int64_t i) { return double(i); }).sum().item<double>() << std::endl;",
                     "try { tils::parfor(50, [](std::int64_t i) { if (i == 7) throw std::runtime_error(\"iteration 7\"); }); } catch (const std::exception& e) { std::cout << \"caught \" << e.what() << std::endl; }",
                     "std::atomic<int> reached{0};\nstd::atomic<int> thrown{0};\nstd::exception_ptr saved;",
                     "std::thread([] { try { throw std::runtime_error(\"in thread\"); } catch (const std::exception& e) { std::cout << \"thread caught \" << e.what() << std::endl; } }).join();",
                     "std::thread([] { try { throw std::runtime_error(\"kept\"); } catch (...) { saved = std::current_exception(); } }).join();\nstd::cout << \"saved \" << (saved ? 1 : 0) << std::endl;",
                     "try { std::rethrow_exception(saved); } catch (const std::exception& e) { std::cout << \"rethrown \" << e.what() << std::endl; }",
                     "try { tils::parfor(50, [](std::int64_t i) { ++reached; if (i == 7) { ++thrown; throw std::runtime_error(\"iteration 7\"); } }); std::cout << \"parfor returned\" << std::endl; } catch (...) { std::cout << \"parfor threw\" << std::endl; }\nstd::cout << reached.load() << \" \" << thrown.load() << std::endl;",
                     "saved = nullptr;\ntry { throw std::runtime_error(\"main a\"); } catch (...) { saved = std::current_exception(); }\nstd::cout << \"main catch-all saved \" << (saved ? 1 : 0) << std::endl;",
                     "saved = nullptr;\ntry { throw std::runtime_error(\"main b\"); } catch (const std::exception& e) { saved = std::current_exception(); }\nstd::cout << \"main typed saved \" << (saved ? 1 : 0) << std::endl;",
                     "auto made = std::make_exception_ptr(std::runtime_error(\"made\"));\ntry { std::rethrow_exception(made); } catch (const std::exception& e) { std::cout << \"made rethrown \" << e.what() << std::endl; }",
                     "try { throw 7; } catch (...) { auto p = std::current_exception(); std::cout << \"int saved \" << (p ? 1 : 0) << std::endl; }",
                     "extern \"C\" void** __cdecl __current_exception();\nextern \"C\" __declspec(dllimport) void* __stdcall GetModuleHandleA(const char*);\nextern \"C\" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameA(void*, char*, unsigned long);" if sys.platform == "win32" else "int windows_only_probe = 0;",
                     "try { throw std::runtime_error(\"p\"); } catch (...) { void** slot = __current_exception(); char file[300] = {0}; GetModuleFileNameA(GetModuleHandleA(\"vcruntime140.dll\"), file, 300); auto* rec = (unsigned char*)*slot; std::cout << \"slot \" << (void*)slot << \" holds \" << *slot << \" code \" << std::hex << *(unsigned*)rec << \" params \" << std::dec << *(unsigned*)(rec + 24) << \" magic \" << std::hex << *(unsigned long long*)(rec + 32) << \" thrown-object \" << *(void**)(rec + 40) << \" info \" << *(void**)(rec + 48) << \" base \" << *(void**)(rec + 56) << std::dec << \" current_exception \" << (std::current_exception() ? 1 : 0) << \" runtime \" << file << std::endl; }" if sys.platform == "win32" else "int windows_only_probe2 = 0;",
                     "try { throw std::runtime_error(\"x\"); } catch (...) { std::cout << \"uncaught count \" << std::uncaught_exceptions() << \" rethrow follows\" << std::endl; try { throw; } catch (const std::exception& e) { std::cout << \"bare rethrow \" << e.what() << std::endl; } }",
                     "try { throw std::runtime_error(\"caught here\"); } catch (const std::exception& e) { std::cout << e.what() << std::endl; }",
                     "int caught = 0;\ntry { throw 5; } catch (int v) { caught = v; }\nstd::cout << caught << std::endl;",
                     "void thrower() { throw std::runtime_error(\"inner\"); }\nvoid holder() { try { thrower(); } catch (const std::exception& e) { std::cout << e.what() << std::endl; } }\nholder();"):
            print(repr(run(code, timeout=600)), flush=True)
        km.shutdown_kernel(now=True)
        return

    section("volume: %d cells that build on each other" % args.cells)
    run("long total = 0;")
    bad = 0
    for i in range(1, args.cells + 1):
        r = run("total += %d;\nlong step%d = total;\nstd::cout << step%d << std::endl;" % (i, i, i), label="volume cell")
        if r["error"] or r["text"].strip() != str(i * (i + 1) // 2):
            bad += 1
            if bad <= 3:
                check("volume cell %d" % i, False, r)
    check("every volume cell printed the running total", bad == 0, "%d wrong" % bad)
    r = run("std::cout << step1 + step%d << std::endl;" % args.cells)
    check("a variable from the first cell is still there", r["text"].strip() == str(1 + args.cells * (args.cells + 1) // 2), r)

    section("many definitions: %d rounds" % args.rounds)
    wrong = 0
    for k in range(args.rounds):
        r = run("int churn%d() { return %d; }\nstruct Shape%d { int v = %d; };" % (k, k, k, k))
        r2 = run("std::cout << churn%d() + Shape%d{}.v << std::endl;" % (k, k))
        if r["error"] or r2["text"].strip() != str(2 * k):
            wrong += 1
    check("a function and a type defined under a new name each round", wrong == 0, "%d wrong" % wrong)

    section("let and out.format() in bulk (let binds Pluss types)")
    wrong = 0
    for k in range(args.rounds):
        a, b = k, k * 3 + 1
        r = run("let lo%d, hi%d = pluss::make_series({%d.0}), pluss::make_series({%d.0});\nlet gap%d = hi%d - lo%d;\n"
                "std::cout << out.format(\"{lo%d.items<double>()[0]}..{hi%d.items<double>()[0]} gap {(long)gap%d.items<double>()[0]:>5}\") << std::endl;" % (k, k, a, b, k, k, k, k, k, k), label="let + format")
        want = "%d..%d gap %5d" % (a, b, b - a)
        if r["error"] or r["text"].strip() != want:
            wrong += 1
            if wrong <= 3:
                check("let/format round %d" % k, False, (want, r))
    check("let binds several values and format reads them, every round", wrong == 0, "%d wrong" % wrong)
    r = run("let spread(const let& values) {\n  return values.min(), values.max(), values.mean();\n}\n"
            "let vals = pluss::make_series({4.0, 9.0, 2.0, 7.0});\nlet mn, mx, avg = spread(vals);\n"
            "std::cout << out.format(\"{mn.item<double>()} {mx.item<double>()} {avg.item<double>():.2f}\") << std::endl;")
    check("a let function returns several values", r["text"].strip() == "2 9 5.50", r)
    r = run("double total2 = 8.0; int count2 = 3; int width = 9, precision = 2;\n"
            "std::cout << out.format(\"{total2=}\") << \"|\" << out.format(\"mean {total2 / count2:{width}.{precision}f}\") << \"|\""
            " << out.format(\"{count2 > 2 ? \\\"many\\\" : \\\"few\\\"}\") << \"|\" << out.format(\"{{literal}} {count2}\") << std::endl;")
    check("format: name=, nested width, a condition, literal braces", r["text"].strip() == "total2=8|mean      2.67|many|{literal} 3", r)
    r = run("let first, _ = pluss::make_series({4.0}), pluss::make_series({5.0});\nstd::cout << first.sum().item<double>() << std::endl;")
    check("an underscore drops a result", r["text"].strip() == "4", r)
    r = run("std::string long_text(5000, 'q');\nstd::cout << out.format(\"{long_text.size()} chars, first {long_text[0]}\") << std::endl;")
    check("format with a call and an index inside the braces", r["text"].strip() == "5000 chars, first q", r)
    r = run("let broken = ;")
    check("a bad let line is an error, not a hang", r["error"] is not None, r)
    r = run("std::cout << out.format(\"{lo%d.items<double>()[0]} and {hi%d.items<double>()[0]}\") << std::endl;" % (args.rounds - 1, args.rounds - 1))
    check("the session still reads names after that error", r["text"].strip() == "%d and %d" % (args.rounds - 1, (args.rounds - 1) * 3 + 1), r)

    section("errors keep the session")
    run("int keep = 41;")
    wrong = 0
    for k in range(args.rounds // 2):
        kind = ["throw std::runtime_error(\"boom %d\");" % k, "throw %d;" % k, "throw std::out_of_range(\"range %d\");" % k,
                "pluss::validate::check(false, \"checked %d\");" % k, "int x = ;", "undeclared_name_%d" % k][k % 6]
        r = run(kind, label="error cell")
        s = run("++keep; std::cout << keep << std::endl;", label="after error")
        if r["error"] is None or s["text"].strip() != str(42 + k):
            wrong += 1
            if wrong <= 3:
                check("error round %d (%s)" % (k, kind), False, (r, s))
    check("every error was reported and the variables were kept", wrong == 0, "%d wrong" % wrong)
    r = run("try { throw std::runtime_error(\"caught here\"); } catch (const std::exception& e) { std::cout << e.what() << std::endl; }")
    check("a throw caught inside a cell works", r["text"].strip() == "caught here", r)
    r = run("struct Own : std::runtime_error { using std::runtime_error::runtime_error; };\n"
            "try { throw Own(\"own type\"); } catch (const std::runtime_error& e) { std::cout << e.what() << std::endl; }")
    check("a throw of an own type caught by its base works", r["text"].strip() == "own type", r)

    section("interrupts")
    for k in range(4):
        timer = threading.Timer(2, km.interrupt_kernel)
        timer.start()
        r = run("while (true) { volatile double x = 0; for (int i = 0; i < 1000000; ++i) x = x + 1; }", timeout=120, label="interrupted loop")
        timer.cancel()
        s = run("std::cout << keep << std::endl;")
        check("interrupt %d stops the cell and keeps the variables" % (k + 1), r["error"] is not None and s["text"].strip() == str(42 + args.rounds // 2 - 1), (r, s))

    section("a crash restarts the engine")
    r = run("int* bad = nullptr; *bad = 1;", timeout=120)
    check("a crash is reported", r["error"] is not None or "restart" in (r["text"] + r["err"]).lower(), r)
    r = run("#include <pluss/pluss.h>\n#include <pluss/tils/niche.h>\npluss::tils::OutputEngine out;\nint fresh = 6 * 7;\nstd::cout << out.format(\"fresh {fresh}\") << std::endl;", timeout=600)
    check("the next cell runs on the restarted engine, let and format included", r["text"].strip() == "fresh 42", r)

    section("large output")
    r = run("for (int i = 0; i < 50000; ++i) std::cout << \"line \" << i << \"\\n\";\nstd::cout << \"done\" << std::endl;", timeout=600, label="50000 lines")
    check("50000 lines of output arrive", r["text"].rstrip().endswith("done") and r["text"].count("\n") >= 50000, len(r["text"]))
    r = run("std::cout << std::string(3000000, 'z') << std::endl;", timeout=600, label="3 MB line")
    check("a 3 MB line arrives", len(r["text"]) >= 3000000, len(r["text"]))
    r = run("std::cout << \"unicode: \\u03b1 \\u03b2 \\u2211 \\u65e5\\u672c\\u8a9e\" << std::endl;")
    check("unicode comes back", "\u03b1" in r["text"] and "\u65e5\u672c\u8a9e" in r["text"], r)
    r = run("std::cerr << \"to stderr\" << std::endl; std::cout << \"to stdout\" << std::endl;")
    check("stderr and stdout are separate", "to stderr" in r["err"] and "to stdout" in r["text"], r)

    section("threads")
    r = run("#include <pluss/tils.h>\n#include <future>\nnamespace tils = pluss::tils;\nauto sq = tils::parmap(200, [](std::int64_t i) { return double(i * i); });\n"
            "std::cout << std::setprecision(15) << sq.sum().item<double>() << std::endl;", timeout=300)
    check("parmap over 200 items", r["text"].strip() == str(sum(i * i for i in range(200))) , r)
    r = run("std::atomic<long> hits{0};\ntils::parfor(10000, [&](std::int64_t) { ++hits; });\nstd::cout << hits.load() << std::endl;")
    check("parfor runs every iteration once", r["text"].strip() == "10000", r)
    r = run("tils::parfor(50, [](std::int64_t i) { if (i == 7) throw std::runtime_error(\"iteration 7\"); });")
    check("an error inside parfor is reported", r["error"] is not None, r)
    r = run("std::cout << tils::parmap(4, [](std::int64_t i) { return double(i); }).sum().item<double>() << std::endl;")
    check("the workers are fine afterwards", r["text"].strip() == "6", r)
    if sys.platform.startswith("linux"):
        r = run("double acc = 0;\nstd::thread worker([] { for (int i = 1; i <= 3000000; ++i) acc += 1.0 / i; });\nworker.join();\n"
                "std::cout << std::setprecision(8) << acc << std::endl;")
    else:
        r = run("auto fut = std::async(std::launch::async, [] { double s = 0; for (int i = 1; i <= 3000000; ++i) s += 1.0 / i; return s; });\n"
            "std::cout << std::setprecision(8) << fut.get() << std::endl;")
    check("a background task returns", r["text"].strip().startswith("15.49"), r)

    section("large data")
    r = run("auto big = pluss::series::arange(0, 5000000).to(pluss::ScalarType::Float64);\nstd::cout << std::setprecision(15) << big.sum().item<double>() << std::endl;", timeout=300, label="5M-element sum")
    check("a 5,000,000-element Series sums exactly", r["text"].strip() == "12499997500000", r)
    r = run("{\n  std::ofstream f(\"rows.csv\");\n  f << \"id,group,value\\n\";\n  for (int i = 0; i < 200000; ++i) f << i << \",g\" << (i % 7) << \",\" << (i % 100) * 0.5 << \"\\n\";\n  f.close();\n}\n"
            "auto table = pluss::table::DataFrame::load_csv(\"rows.csv\");\nstd::cout << table.ncases() << \" \" << table.nfeatures() << std::endl;", timeout=300, label="200k-row csv")
    check("a 200,000-row table loads", r["text"].strip() == "200000 3", r)
    r = run("auto grouped = table.sql().execute(\"SELECT \\\"group\\\", COUNT(*) AS n, AVG(value) AS m FROM df GROUP BY \\\"group\\\" ORDER BY \\\"group\\\"\");\n"
            "std::cout << grouped.ncases() << std::endl;", timeout=300, label="sql group by")
    check("a group-by in SQL over 200,000 rows gives 7 groups", r["text"].strip() == "7", r)
    r = run("table.head()", timeout=120)
    check("a table is shown inline", "text/html" in r["mime"] or "text/plain" in r["mime"], r)
    r = run("auto fig = table.plot().hist(\"value\", 20);\nfig.show();", timeout=300, label="a figure")
    check("a figure is shown inline", any(m.startswith("image/") for m in r["mime"]) or "text/html" in r["mime"], r)
    r = run("big = pluss::series::zeros({1}, pluss::ScalarType::Float64);\nstd::cout << \"freed\" << std::endl;")
    check("a large Series can be replaced", r["text"].strip() == "freed", r)

    section("the session at the end")
    r = run("std::cout << step1 << \" \" << fresh << std::endl;")
    check("after a crash only later variables remain", r["error"] is not None, r)
    r = run("std::cout << fresh << std::endl;")
    check("the variable made after the restart is there", r["text"].strip() == "42", r)

    km.shutdown_kernel(now=True)
    report()
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

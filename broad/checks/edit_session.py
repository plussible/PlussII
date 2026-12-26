"""Edit-run loop on a real project layout, as a user does it in the notebook.
python edit_session.py <project 10 dir> <kernel>"""
import os, shutil, sys, time
from jupyter_client.manager import start_new_kernel
root, kernel = sys.argv[1], sys.argv[2]
H, C = root + "/include/10_edit_loop/calc.h", root + "/src/calc.cpp"
orig_h, orig_c = open(H).read(), open(C).read()
km, kc = start_new_kernel(kernel_name=kernel, startup_timeout=600, cwd=root + "/notebooks")
bad = []
def run(label, code, expect=None, fail=False, timeout=300):
    got = []; t = time.time()
    r = kc.execute_interactive(code, timeout=timeout, output_hook=lambda m: got.append(m))
    text = "".join((m["content"].get("text") or m["content"].get("evalue") or "") for m in got if m["msg_type"] in ("stream", "error")).strip()
    ok = (r["content"]["status"] == "ok") != fail and (expect is None or expect in text)
    print("%-52s %-5s %5.1fs  %s" % (label, "ok" if ok else "FAIL", time.time() - t, text[:160].replace("\n", " ")), flush=True)
    if not ok: bad.append(label)
try:
    run("include", '#include <pluss/pluss.h>\n#include "10_edit_loop/calc.h"')
    run("version v1", "std::cout << calc::version() << std::endl;", "v1")
    run("tax 20%", "std::cout << calc::tax(1000) << std::endl;", "200")
    for n in range(2, 7):  # edit the implementation five times, with no include in between
        open(C, "w").write(orig_c.replace('"v1"', '"v%d"' % n).replace("0.20", "0.%d" % (10 + n)))
        run("edit implementation -> v%d" % n, "std::cout << calc::version() << ' ' << calc::tax(1000) << std::endl;", "v%d %d" % (n, 100 + 10 * n))
    # add a function to the header and the implementation
    open(H, "w").write(orig_h.replace("}  // namespace calc", "// A new helper.\ndouble net(double income);\n\n}  // namespace calc"))
    open(C, "a").write("\nnamespace calc { double net(double income) { return income - tax(income); } }\n")
    run("header gains net(): call it", "std::cout << calc::net(1000) << std::endl;", "840")
    # add a second one, plus a comment-only change
    cur = open(H).read(); open(H, "w").write(cur.replace("}  // namespace calc", "// Another.\ndouble gross(double net_income);\n\n}  // namespace calc"))
    open(C, "a").write("\nnamespace calc { double gross(double n) { return n / (1 - 0.16); } }\n")
    run("header gains gross(): call it", "std::cout << calc::gross(840) << std::endl;", "1000")
    # change a signature already included: refused, session carries on
    cur = open(H).read(); open(H, "w").write(cur.replace("double tax(double income);", "double tax(double income, double rate);"))
    run("signature change refused (restart hint)", "std::cout << 1 << std::endl;", "Restart the kernel", fail=True)
    run("until the .cpp follows, the build says so (as a C++ build would)", "std::cout << calc::net(1000) << std::endl;", "too few arguments", fail=True)
    # restart and include again: the new header is read
    km.restart_kernel(now=True); kc.wait_for_ready(timeout=120)
    open(C, "w").write(orig_c.replace("double tax(double income) { return income * 0.20; }", "double tax(double income, double rate) { return income * rate; }")
                       + "\nnamespace calc { double net(double i) { return i - tax(i, 0.16); } double gross(double n) { return n / (1 - 0.16); } }\n")
    run("after restart: include", '#include <pluss/pluss.h>\n#include "10_edit_loop/calc.h"')
    run("after restart: new signature", "std::cout << calc::tax(1000, 0.25) << ' ' << calc::net(1000) << std::endl;", "250 840")
finally:
    open(H, "w").write(orig_h); open(C, "w").write(orig_c)
    km.shutdown_kernel(now=True)
print("FAILED:", bad if bad else "none")
sys.exit(1 if bad else 0)

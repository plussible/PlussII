"""Run a notebook cell by cell in the PlussII kernel, store the outputs in it, and write a plain-text transcript.

    python run_notebook.py notebook.ipynb kernel_name [--timeout 600]
Prints one line per cell (status, seconds, first line) and the transcript path. Exit status 1 if any cell failed
unexpectedly (a cell whose first line is '// expect-error' is allowed to fail)."""
import json, os, re, sys, threading, time
from jupyter_client.manager import start_new_kernel

path, kernel = sys.argv[1], sys.argv[2]
timeout = int(sys.argv[sys.argv.index("--timeout") + 1]) if "--timeout" in sys.argv else 600
nb = json.load(open(path))
cwd = os.path.dirname(os.path.abspath(path))
km, kc = start_new_kernel(kernel_name=kernel, startup_timeout=600, cwd=cwd)
transcript, failed, count = [], 0, 0
t_all = time.time()
for cell in nb["cells"]:
    if cell["cell_type"] != "code":
        continue
    src = cell["source"] if isinstance(cell["source"], str) else "".join(cell["source"])
    got, t = [], time.time()
    stop = re.match(r"\s*// interrupt-after (\d+)", src)
    timer = threading.Timer(int(stop.group(1)) * float(os.environ.get("INTERRUPT_SCALE", "1")), km.interrupt_kernel) if stop else None
    if timer: timer.start()
    try:
        r = kc.execute_interactive(src, timeout=timeout, output_hook=lambda m: got.append(m))
        status = r["content"]["status"]
    except Exception as e:  # timeout
        status = "TIMEOUT"
    if timer: timer.cancel()
    count += 1
    cell["execution_count"], cell["outputs"] = count, []
    text_parts = []
    for m in got:
        c = m["content"]
        if m["msg_type"] == "stream":
            cell["outputs"].append({"output_type": "stream", "name": c["name"], "text": c["text"]}); text_parts.append(c["text"])
        elif m["msg_type"] in ("display_data", "execute_result"):
            o = {"output_type": m["msg_type"], "data": c["data"], "metadata": c.get("metadata", {})}
            if m["msg_type"] == "execute_result": o["execution_count"] = count
            cell["outputs"].append(o)
            kinds = [k for k in c["data"] if k != "text/plain"]
            text_parts.append((c["data"].get("text/plain") or "") + ("  [%s]" % ",".join(kinds) if kinds else ""))
        elif m["msg_type"] == "error":
            cell["outputs"].append({"output_type": "error", "ename": c["ename"], "evalue": c["evalue"], "traceback": c["traceback"]})
            text_parts.append("ERROR " + c["evalue"])
    secs = time.time() - t
    expected = src.lstrip().startswith("// expect-error") or bool(stop)
    bad = (status != "ok") != expected
    failed += bad
    first = src.strip().split("\n")[0][:60]
    print("%2d %-7s %6.1fs %s %-60s" % (count, status, secs, "!!" if bad else "  ", first), flush=True)
    transcript.append("--- [%d] %s (%.1fs)\n%s\n%s" % (count, status, secs, src, "".join(text_parts)))
json.dump(nb, open(path, "w"), indent=1)
open(path.replace(".ipynb", ".transcript.txt"), "w").write("\n".join(transcript))
print("total %.0fs, %d cell(s), %d unexpected" % (time.time() - t_all, count, failed))
km.shutdown_kernel(now=True)
sys.exit(1 if failed else 0)

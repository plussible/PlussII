#!/usr/bin/env python3
"""Build the plot engine of a shared PlussBI page as a WebAssembly module.

The editor draws every plot with picture::draw_picture (BI_tools/PlotPicture.h). A shared page carries this module so the browser
draws a filtered plot with the very same code, and the picture it shows is the picture the editor would draw.

    python3 build.py --emsdk <emsdk folder> --gen <pluss build folder>/gen [--deps <dependency include folder>] [--work <folder>]

It writes plot_engine.js (the loader, web only), plot_engine.wasm.gz and plot_engine.stamp next to this file. Run it again whenever
the drawing code of PlussPl, the Series core, PlotPicture.h or PlotEngine.cpp changes: the stamp holds a hash of every source the
module is built from, and the editor's tests report a module whose stamp no longer matches them.
"""
import argparse, concurrent.futures, glob, gzip, hashlib, os, shutil, subprocess, sys
from pathlib import Path

here = Path(__file__).resolve().parent
root = here.parents[3]


def sources():
    out = []
    for pattern in ["PlussPl/src/engines/spatex/*.cpp", "PlussPl/src/plotism/core/*.cpp", "PlussPl/src/plotism/render/*.cpp",
                    "PlussPl/src/plotism/views/*.cpp", "PlussQit/src/CodeM/Traverse/*.cpp", "PlussQit/src/CodeM/compat/*.cpp",
                    "PlussQit/src/CodeM/core/*.cpp", "PlussQit/src/CodeM/native/cpu/*.cpp", "PlussQit/src/CodeM/native/cuda/*.cpp",
                    "PlussQit/src/CodeM/native/mps/*.cpp", "PlussQit/src/CodeN/compat/*.cpp", "PlussQit/src/CodeN/core/*.cpp",
                    "PlussQit/src/CodeN/native/cpu/*.cpp"]:
        out += sorted(glob.glob(str(root / pattern)))
    skip = {"PlussQit/src/CodeM/native/cpu/BinaryOps.cpp", "PlussQit/src/CodeM/native/cpu/Compare.cpp",
            # a browser has no stack to read, so the traceback pieces are replaced by stack_trace.cpp
            "PlussQit/src/CodeM/core/StackTrace.cpp"}
    return [s for s in out if os.path.relpath(s, root) not in skip]


def digest(files, headers):
    h = hashlib.sha256()
    for f in sorted(files) + sorted(headers):
        h.update(os.path.relpath(f, root).encode())
        h.update(Path(f).read_bytes())
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--emsdk", required=False)
    ap.add_argument("--gen", required=False, help="the gen folder of a pluss build (ops_generated.cpp and its headers)")
    ap.add_argument("--deps", help="include folder of the pluss dependency pack")
    ap.add_argument("--work", default=str(here / "build"))
    ap.add_argument("--opt", default="-Oz")
    ap.add_argument("--check", action="store_true", help="only report whether plot_engine.wasm.gz is current for the sources")
    ap.add_argument("--reuse", action="store_true", help="link the objects of an earlier run without compiling again")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    args = ap.parse_args()
    if args.check:
        files = sources() + [str(here / "stack_trace.cpp"), str(here / "PlotEngine.cpp")]
        headers = [str(p) for p in (root / "PlussTils/include/BI_tools").glob("*.h")]
        current = (here / "plot_engine.stamp").read_text().strip() == digest(files, headers)
        print("current" if current else "stale: build the module again")
        sys.exit(0 if current else 1)
    if not args.emsdk or not args.gen: sys.exit("pass --emsdk and --gen to build the module")
    emsdk, gen, work = Path(args.emsdk), Path(args.gen), Path(args.work)
    deps = args.deps
    if not deps:
        packs = sorted(glob.glob(os.path.expanduser("~/Library/Caches/pluss/packs/deps-*/include")) +
                       glob.glob(os.path.expanduser("~/.cache/pluss/packs/deps-*/include")))
        if not packs: sys.exit("no dependency pack found; pass --deps")
        deps = packs[-1]
    env = dict(os.environ)
    shell = f'source "{emsdk}/emsdk_env.sh" >/dev/null 2>&1; '
    includes = [root / "PlussTils/include", root / "PlussQit/include", root / "PlussQit/src", root / "PlussPl/include",
                root / "PlussPl/src", root / "PlussMa/include", root, gen, Path(deps)]
    flags = ["-std=c++20", args.opt, "-DNDEBUG", "-fwasm-exceptions", "-DPLUSS_HAS_CUDA=0", "-DPLUSS_HAS_MPS=0",
             "-DPLUSS_HAS_ACCELERATE=0", "-DPLUSSQIT_CPU_BLAS_PROVIDER=0", "-DPLUSS_CODEM_GEN_AVAILABLE", "-DCODEN_BUILD_MAIN_LIB",
             "-DCODEH_ENABLE_DURATION_SURFACE", "-DCODEH_ENABLE_INDEX_ACCESSOR_SURFACE", "-DCODEH_ENABLE_TIMELINE_SURFACE"]
    flags += [f"-I{i}" for i in includes]
    files = sources() + [str(here / "stack_trace.cpp"), str(here / "PlotEngine.cpp")]
    compiled = files + [str(gen / "CodeM/ops/ops_generated.cpp")]   # the generated operations follow from the sources already hashed
    headers = [str(p) for p in (root / "PlussTils/include/BI_tools").glob("*.h")]
    objects = work / "objects"
    objects.mkdir(parents=True, exist_ok=True)

    def object_of(source):
        return objects / (hashlib.sha1(source.encode()).hexdigest()[:10] + "_" + Path(source).stem + ".o")

    def compile_one(source):
        out = object_of(source)
        r = subprocess.run(["bash", "-c", shell + "emcc " + " ".join(f'"{f}"' for f in flags) + f' -c "{source}" -o "{out}"'],
                           capture_output=True, text=True)
        if r.returncode: return source, r.stderr[-1500:]
        return source, None

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        failed = [] if args.reuse else [(s, e) for s, e in pool.map(compile_one, compiled) if e]
    for s, e in failed: print("FAILED", s, "\n", e)
    if failed: sys.exit(1)
    objs = sorted(object_of(source) for source in compiled)   # only this run's sources: an object left by an earlier folder or file must not be linked
    link = ["--no-entry", "-sMODULARIZE=1", "-sEXPORT_NAME=PlussPlotEngine", "-sALLOW_MEMORY_GROWTH=1", "-sINITIAL_MEMORY=33554432",
            "-sEXPORTED_FUNCTIONS=_pluss_draw,_pluss_card,_malloc,_free", "-sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToUTF8,lengthBytesUTF8",
            "-sINCOMING_MODULE_JS_API=wasmBinary", "-sFILESYSTEM=0", "-fwasm-exceptions", args.opt]
    for variant, environment in (("plot_engine", "web"), ("plot_engine_node", "web,node")):
        out = work / (variant + ".js")
        r = subprocess.run(["bash", "-c", shell + "em++ " + " ".join(f'"{o}"' for o in objs) + " " + " ".join(link) +
                            f" -sENVIRONMENT={environment} -o \"{out}\""], capture_output=True, text=True)
        if r.returncode: sys.exit("link failed:\n" + "\n".join(l for l in r.stderr.splitlines() if "warning" not in l)[-3000:])
    shutil.copy(work / "plot_engine.js", here / "plot_engine.js")
    (here / "plot_engine.wasm.gz").write_bytes(gzip.compress((work / "plot_engine.wasm").read_bytes(), 9, mtime=0))
    (here / "plot_engine.stamp").write_text(digest(files, headers) + "\n")
    print("wasm", (work / "plot_engine.wasm").stat().st_size, "gz", (here / "plot_engine.wasm.gz").stat().st_size,
          "glue", (here / "plot_engine.js").stat().st_size)


main()

"""Builds the Windows notebook engine (engine_windows.cpp) against the LLVM libraries of a package (conda-forge's llvmdev and
clangdev carry them; the LLVM installer for Windows does not). The program is shipped prebuilt in the Windows download.

    python build_windows_engine.py <LLVM package's Library folder> <output .exe>
"""
import glob
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_library  # noqa: E402


def build(prefix, out):
    make_library.visual_studio_environment()
    lib = os.path.join(prefix, "lib")
    need = ["clangInstallAPI", "clangInterpreter", "clangFrontendTool", "clangStaticAnalyzerFrontend", "clangStaticAnalyzerCheckers", "clangStaticAnalyzerCore", "clangTooling", "clangToolingCore", "clangToolingInclusions", "clangToolingInclusionsStdlib", "clangFormat", "clangToolingRefactoring", "clangIndex", "clangTransformer", "clangFrontend", "clangCodeGen", "clangSema", "clangParse", "clangAST", "clangLex", "clangBasic",
            "clangDriver", "clangSerialization", "clangAnalysis", "clangEdit", "clangSupport", "clangASTMatchers", "clangAPINotes", "clangARCMigrate",
            "clangRewrite", "clangRewriteFrontend", "clangCrossTU", "clangExtractAPI"]
    libs = [os.path.join(lib, n + ".lib") for n in need if os.path.exists(os.path.join(lib, n + ".lib"))]
    config = os.path.join(prefix, "bin", "llvm-config.exe")
    llvm_libs = [x for x in glob.glob(os.path.join(lib, "LLVM*.lib")) if "LLVM-C" not in x and "LLVMgold" not in x]
    system = ["-l" + x[:-4] if x.endswith(".lib") else x for x in subprocess.run([config, "--link-static", "--system-libs"], capture_output=True, text=True).stdout.split()]
    FIX = {"zstd.dll": "zstd", "z": "zlib"}
    system = [("-l" + FIX.get(x[2:], x[2:])) for x in system if x[2:] not in ("xml2",)]
    compiler = os.path.join(prefix, "bin", "clang++.exe")

    cmd = [compiler, "-std=c++17", "-O1", "-fms-runtime-lib=dll", "-D_CRT_SECURE_NO_WARNINGS", "-w", "-I", os.path.join(prefix, "include"),
           os.path.join(HERE, "engine_windows.cpp"), "-o", out, "-fuse-ld=lld", "-L", lib, "-lversion", "-lpsapi"] + libs + llvm_libs + system
    done = subprocess.run(cmd, capture_output=True, text=True)
    if done.returncode:
        sys.stderr.write((done.stdout + done.stderr)[-3000:])
        return False
    return True


def copy_dependents(exe, prefix):
    """The DLLs of the LLVM package that the program loads (compression libraries) go beside it, so it runs where that package is not."""
    shown = subprocess.run(["dumpbin", "/dependents", exe], capture_output=True, text=True).stdout
    for line in shown.splitlines():
        name = line.strip()
        if name.lower().endswith(".dll") and os.path.exists(os.path.join(prefix, "bin", name)):
            shutil.copy2(os.path.join(prefix, "bin", name), os.path.dirname(exe))
            print("copied", name)


def copy_runtime(exe):
    """The newest Visual C++ runtime of the Visual Studio this was built with goes beside the program, so the one it holds is the one
    that matches the headers its cells are compiled against (an older copy in the system folder lacks functions the headers call)."""
    vswhere = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if not os.path.exists(vswhere):
        return
    root = subprocess.run([vswhere, "-latest", "-products", "*", "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
    found = sorted(glob.glob(os.path.join(root, "VC", "Redist", "MSVC", "*", "x64", "Microsoft.VC*.CRT"))) if root else []
    if not found:
        return
    for name in ("vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll", "msvcp140_1.dll", "msvcp140_2.dll", "msvcp140_atomic_wait.dll"):
        if os.path.exists(os.path.join(found[-1], name)):
            shutil.copy2(os.path.join(found[-1], name), os.path.dirname(exe))
            print("copied", name, "from", found[-1])


if __name__ == "__main__":
    ok = build(sys.argv[1], os.path.abspath(sys.argv[2]))
    if ok:
        copy_dependents(os.path.abspath(sys.argv[2]), sys.argv[1])
        copy_runtime(os.path.abspath(sys.argv[2]))
    sys.exit(0 if ok else 1)

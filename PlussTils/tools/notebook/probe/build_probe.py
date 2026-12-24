"""Builds mini_engine.cpp against the LLVM of a package and runs cells through it (a temporary probe)."""
import glob
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import make_library  # noqa: E402
import glob as _glob
from pluss_kernel_paths import runtime_libraries  # noqa: E402

prefix = sys.argv[1]  # <env>\Library
make_library.visual_studio_environment()
lib = os.path.join(prefix, "lib")
clangs = [p for p in glob.glob(os.path.join(lib, "clang*.lib")) if not any(x in os.path.basename(p) for x in ("Tidy", "clangd", "Format", "Index", "Rewrite", "Tooling", "StaticAnalyzer", "Refactor", "Doc", "Include", "Transformer", "Include", "Lsp", "Query", "Move", "Reorder", "Change", "Dependency", "Cpp", "ExtractAPI", "Rename", "Move"))]
need = ["clangInstallAPI", "clangInterpreter", "clangFrontendTool", "clangStaticAnalyzerFrontend", "clangStaticAnalyzerCheckers", "clangStaticAnalyzerCore", "clangTooling", "clangToolingCore", "clangToolingInclusions", "clangToolingInclusionsStdlib", "clangFormat", "clangToolingRefactoring", "clangIndex", "clangTransformer", "clangFrontend", "clangCodeGen", "clangSema", "clangParse", "clangAST", "clangLex", "clangBasic",
        "clangDriver", "clangSerialization", "clangAnalysis", "clangEdit", "clangSupport", "clangASTMatchers", "clangAPINotes", "clangARCMigrate",
        "clangRewrite", "clangRewriteFrontend", "clangCrossTU", "clangExtractAPI"]
libs = [os.path.join(lib, n + ".lib") for n in need if os.path.exists(os.path.join(lib, n + ".lib"))]
config = os.path.join(prefix, "bin", "llvm-config.exe")
llvm_libs = [x for x in glob.glob(os.path.join(lib, "LLVM*.lib")) if "LLVM-C" not in x and "LLVMgold" not in x]
system = ["-l" + x[:-4] if x.endswith(".lib") else x for x in subprocess.run([config, "--link-static", "--system-libs"], capture_output=True, text=True).stdout.split()]
FIX = {"zstd.dll": "zstd", "z": "zlib"}
system = [("-l" + FIX.get(x[2:], x[2:])) for x in system if x[2:] not in ("xml2",)]
print("system libs", system, [n for n in os.listdir(lib) if any(k in n.lower() for k in ("zlib", "zstd", "xml2", "libz"))], flush=True)
compiler = os.path.join(prefix, "bin", "clang++.exe")
out = os.path.abspath("mini_engine.exe")
cmd = [compiler, "-std=c++17", "-O1", "-fms-runtime-lib=dll", "-D_CRT_SECURE_NO_WARNINGS", "-w", "-I", os.path.join(prefix, "include"),
       os.path.join(HERE, "mini_engine.cpp"), "-o", out, "-fuse-ld=lld", "-L", lib, "-lversion"] + libs + llvm_libs + system
done = subprocess.run(cmd, capture_output=True, text=True)
print("build exit", done.returncode)
print((done.stdout + done.stderr)[-1800:])
if done.returncode:
    sys.exit(1)
resource = subprocess.run([compiler, "-print-resource-dir"], capture_output=True, text=True).stdout.strip()
base = ["-std=c++20", "-fms-runtime-lib=dll", "-fno-threadsafe-statics", "-w", "-D_CRT_SECURE_NO_WARNINGS", "-resource-dir", resource]
cells = ['#include <iostream>\n#include <stdexcept>\n#include <string>\n#include <cstdlib>\nnamespace std { class _Facet_base; void __cdecl _Facet_Register(_Facet_base*) {} }\nvoid operator delete(void* p, std::size_t) noexcept { std::free(p); }\nint kept = 5;\nstd::cout << "hello " << kept << std::endl;',
         'void probe() { char* frame = (char*)__builtin_frame_address(0); try { throw 3; } catch (int v) { char* inner = (char*)__builtin_frame_address(0); char* spv = (char*)__builtin_stack_save(); std::cout << "sp in funclet " << (void*)spv << std::endl; std::cout << "frame " << (void*)frame << " funclet frame " << (void*)inner << " &v " << (void*)&v << " v " << v << std::endl; for (int off = -160; off <= 256; off += 4) { int w = *(int*)(frame + off); if (w == 3) std::cout << "  a 3 at frame+" << off << std::endl; } } }',
         'probe();',
         'void probe2() { void* frame = __builtin_frame_address(0); try { throw std::out_of_range("x"); } catch (const std::out_of_range& e) { std::cout << "frame " << frame << " &e " << (void*)&e << " ref " << (void*)(&e) << std::endl; } }',
         'probe2();',
         'std::cout << "kept still " << kept << std::endl;']
env = dict(os.environ)
env["PATH"] = os.path.join(prefix, "bin") + os.pathsep + env["PATH"]
head = "".join("%lib " + x + "\n" for x in runtime_libraries())
done = subprocess.run([out] + base, input=(head + "\n".join(cells)).encode(), capture_output=True, timeout=300, env=env)
print("run exit", hex(done.returncode & 0xFFFFFFFF))
print(done.stdout.decode(errors="replace")[-800:])
print("\n".join(l for l in done.stderr.decode(errors="replace").splitlines() if not l.startswith(("section", "pdata", "base", "RtlAdd", "  catchable"))))

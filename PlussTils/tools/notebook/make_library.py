"""Link the PlussII static libraries into one shared library that clang-repl can load.

clang-repl compiles each cell in memory and resolves PlussII's functions from a shared library, so
the static libraries of a PlussII download are joined into one. Usage:

    python3 make_library.py /path/to/plussii-download /path/to/libpluss_all.dylib
"""
import glob
import os
import platform
import subprocess
import sys


def visual_studio_environment():
    """Puts the Visual Studio library and include folders in the environment when they are not there yet (a plain
    terminal has none), by running the command file Visual Studio provides for it and reading what it set."""
    if os.environ.get("LIB"):
        return
    vswhere = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if not os.path.exists(vswhere):
        sys.exit("Visual Studio (or its Build Tools) was not found: the notebook needs its libraries to join PlussII into one DLL")
    root = subprocess.run([vswhere, "-latest", "-products", "*", "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
    batch = os.path.join(root, "VC", "Auxiliary", "Build", "vcvars64.bat")
    if not root or not os.path.exists(batch):
        sys.exit("Visual Studio was found, but not its C++ tools (VC\\Auxiliary\\Build\\vcvars64.bat): add the C++ workload")
    text = subprocess.run('cmd /c ""%s" >nul && set"' % batch, capture_output=True, text=True, shell=True).stdout
    for line in text.splitlines():
        name, _, value = line.partition("=")
        if name.upper() in ("LIB", "INCLUDE", "LIBPATH", "PATH"):
            os.environ[name.upper() if name.upper() != "PATH" else "PATH"] = value


def windows_library(prefix, output):
    """The Windows form: one DLL that exports every function and variable of PlussII's own libraries.

    The libraries of the download are joined whole, the third-party ones beside them only as far as they are used. The
    export list is read from the libraries themselves; a DLL holds up to 65,535 names and PlussII's come to about thirty
    thousand."""
    import shutil
    visual_studio_environment()
    lib_dir = os.path.join(prefix, "lib")
    own = sorted(glob.glob(os.path.join(lib_dir, "*.lib")))
    native = sorted(glob.glob(os.path.join(lib_dir, "pluss-native", "*.lib")))
    if not own:
        sys.exit("no libraries under " + lib_dir)
    nm = shutil.which("llvm-nm") or sys.exit("llvm-nm was not found (it comes with LLVM)")
    link = shutil.which("lld-link") or sys.exit("lld-link was not found (it comes with LLVM)")
    skip = ("??_C@_", "__real@", "__xmm@", "__imp_", "$", ".", "__")
    code, data = set(), set()
    for lib in own:
        text = subprocess.run([nm, "-g", "--defined-only", lib], check=True, capture_output=True, text=True).stdout
        for line in text.splitlines():
            parts = line.split()
            if len(parts) < 2 or len(parts[-2]) != 1 or not parts[-2].isalpha():
                continue
            kind, name = parts[-2], parts[-1]
            if name.startswith(skip):
                continue
            (data if kind in "DdBbRrCcVv" else code).add(name)
    code -= data
    # The standard library keeps some of its own code and tables as static parts of msvcprt.lib (searching, minimum,
    # reversing, the number-printing tables); a cell that uses a vector or prints a number calls them, so those are linked
    # in and exported with the rest.
    helpers = set()
    for folder in os.environ.get("LIB", "").split(os.pathsep):
        candidate = os.path.join(folder, "msvcprt.lib")
        if folder and os.path.isfile(candidate):
            text = subprocess.run([nm, "-g", "--defined-only", candidate], check=True, capture_output=True, text=True).stdout
            for line in text.splitlines():
                parts = line.split()
                if len(parts) != 3:
                    continue
                kind, name = parts[1], parts[2]
                if kind == "T" and name.startswith("__std_"):
                    code.add(name)
                    helpers.add(name)
                elif kind in "RDB" and name.startswith("?") and not name.startswith(("??_C@", "?_OptionsStorage")):
                    data.add(name)
                    helpers.add(name)
            break
    code -= data
    if len(code) + len(data) > 65535:
        sys.exit("PlussII has %d names to export, and a DLL holds 65,535" % (len(code) + len(data)))
    definition = os.path.splitext(output)[0] + ".def"
    with open(definition, "w") as out:
        out.write("EXPORTS\n")
        out.writelines("    %s\n" % name for name in sorted(code))
        out.writelines("    %s DATA\n" % name for name in sorted(data))
    cmd = [link, "/DLL", "/NOLOGO", "/MACHINE:X64", "/OUT:" + output, "/DEF:" + definition, "/IMPLIB:" + os.path.splitext(output)[0] + ".lib"]
    cmd += ["/WHOLEARCHIVE:" + lib for lib in own] + native
    cmd += ["/INCLUDE:" + name for name in sorted(helpers)] + (["msvcprt.lib"] if helpers else [])
    cmd += [name + ".lib" for name in ("advapi32", "bcrypt", "crypt32", "secur32", "ws2_32", "iphlpapi", "user32", "gdi32", "comdlg32", "shell32", "kernel32", "winspool", "ole32", "oleaut32", "uuid", "wldap32", "normaliz")]
    subprocess.run(cmd, check=True)
    print("wrote", output, "with", len(code) + len(data), "exported names")


def main(prefix, output):
    if platform.system() == "Windows":
        return windows_library(prefix, output)
    libs = sorted(glob.glob(os.path.join(prefix, "lib", "*.a"))) + sorted(glob.glob(os.path.join(prefix, "lib", "pluss-native", "*.a")))
    shared = sorted(glob.glob(os.path.join(prefix, "lib", "*.dylib"))) + sorted(glob.glob(os.path.join(prefix, "lib", "*.so")))
    if not libs:
        sys.exit("no static libraries under " + os.path.join(prefix, "lib"))
    lib_dir = os.path.join(prefix, "lib")
    if platform.system() == "Darwin":
        frameworks = ["Accelerate", "Cocoa", "UniformTypeIdentifiers", "WebKit", "QuartzCore", "CoreText", "CoreFoundation", "CoreGraphics", "CoreVideo", "Metal"]
        cmd = ["/usr/bin/clang++", "-dynamiclib", "-arch", platform.machine(), "-Wl,-all_load", "-Wl,-undefined,dynamic_lookup"]
        cmd += libs + shared
        for name in frameworks:
            cmd += ["-framework", name]
        cmd += ["-lcurl", "-lsqlite3", "-ldl", "-lm", "-lpthread", "-Wl,-rpath," + lib_dir, "-install_name", "@rpath/" + os.path.basename(output), "-o", output]
    else:
        cmd = ["c++", "-shared", "-fPIC", "-Wl,--whole-archive"] + libs + ["-Wl,--no-whole-archive"] + shared
        cmd += ["-lcurl", "-lsqlite3", "-ldl", "-lm", "-lpthread", "-Wl,-rpath," + lib_dir, "-o", output]
    subprocess.run(cmd, check=True)
    print("wrote", output)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])

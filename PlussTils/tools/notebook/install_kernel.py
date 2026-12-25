"""Install the PlussII kernel for Jupyter (prototype).

    pluss kernel install [name]          (or --name name)

Several kernels can be installed side by side, each under its own name (from different downloads, say), each with its
own shared library. The name is also what Jupyter and VS Code show for the kernel; `pluss kernel list` shows them and `pluss kernel remove name` removes one.

or, by hand, python3 install_kernel.py [--prefix /path/to/plussii-download] [--clang-repl /path/to/clang-repl]

The download's folder, clang-repl and (on macOS) an SDK that clang-repl can read are looked for
when they are not given. The shared library is built into ~/.pluss the first time.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))

# The kernel installed when no --name is given, and the language every PlussII kernel declares. Editors ask a kernel for
# completions under the language it declares, and VS Code names its C++ cells "cpp", so the two must match.
KERNEL_NAME = "pluss"
KERNEL_LANGUAGE = "cpp"
KERNEL_SCRIPT = "pluss_kernel.py"
# What Jupyter accepts as a kernel's name (it compares names without regard to case, so they are kept in lower case).
NAME_PATTERN = re.compile(r"^[a-z0-9][a-z0-9._-]*$")


def kernel_library(name):
    """Where the kernel called `name` keeps its shared library: one per kernel, so installing one never replaces another's."""
    if sys.platform == "win32":
        return os.path.join(os.path.expanduser("~"), ".pluss", "kernels", name, "pluss_all.dll")
    suffix = ".dylib" if sys.platform == "darwin" else ".so"
    return os.path.join(os.path.expanduser("~"), ".pluss", "kernels", name, "libpluss_all" + suffix)


def pluss_kernels():
    """(name, spec) of every installed kernel that is a PlussII kernel (its program is pluss_kernel.py), by name."""
    from jupyter_client.kernelspec import KernelSpecManager
    manager = KernelSpecManager()
    found = []
    for name in sorted(manager.find_kernel_specs()):
        try:
            spec = manager.get_kernel_spec(name)
        except Exception:  # a broken kernel of another program is not ours to report
            continue
        if len(spec.argv) > 1 and os.path.basename(spec.argv[1]) == KERNEL_SCRIPT:
            found.append((name, spec))
    return found


def download_of(spec):
    """The PlussII download a kernel was installed from (the folder that holds its include folder)."""
    env = spec.env or {}
    if env.get("PLUSS_PIN"):  # a kernel kept on one download
        return env["PLUSS_PIN"]
    include = env.get("PLUSS_INCLUDE", "")  # a kernel made before kernels followed: its own paths
    if include:
        return os.path.dirname(include.rstrip("/\\"))
    import kernel_follow  # a following kernel runs whatever `pluss setup` chose
    return kernel_follow.current_download()


def is_legacy(spec):
    """A kernel made before kernels followed: it names the download's paths itself."""
    env = spec.env or {}
    return bool(env.get("PLUSS_INCLUDE")) and not env.get("PLUSS_PIN")


def register(name, spec):
    """Write `spec` as the kernel `name` for this user."""
    from jupyter_client.kernelspec import KernelSpecManager
    work = tempfile.mkdtemp(prefix="pluss_kernel_")
    try:
        folder = os.path.join(work, name)
        os.makedirs(folder)
        with open(os.path.join(folder, "kernel.json"), "w") as handle:
            json.dump(spec, handle, indent=2)
        return KernelSpecManager().install_kernel_spec(folder, kernel_name=name, user=True)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def follows(spec):
    """Whether the kernel runs the download in use now (the default), as opposed to one it was kept on."""
    env = spec.env or {}
    return not env.get("PLUSS_PIN") and not env.get("PLUSS_INCLUDE")


def find_clang_repl():
    """clang-repl from the PATH, or from the usual LLVM install folders."""
    found = shutil.which("clang-repl")
    if found:
        return found
    places = ["/opt/homebrew/opt/llvm/bin", "/usr/local/opt/llvm/bin", "/usr/lib/llvm/bin"]
    places += [os.path.join(os.environ.get(variable, ""), "LLVM", "bin") for variable in ("ProgramFiles", "ProgramFiles(x86)") if os.environ.get(variable)]
    places += ["/usr/lib/llvm-%d/bin" % v for v in range(25, 16, -1)]
    for folder in places:
        candidate = os.path.join(folder, "clang-repl.exe" if sys.platform == "win32" else "clang-repl")
        if os.path.exists(candidate):
            return candidate
    return None


def sysroot_works(clang_repl, sysroot):
    """Whether clang-repl can read the C++ library of this SDK (a newer SDK than the LLVM knows fails here)."""
    cmd = [clang_repl, "-Xcc", "-std=c++20", "-Xcc", "-isysroot", "-Xcc", sysroot, "-Xcc", "-nostdinc++",
           "-Xcc", "-isystem", "-Xcc", sysroot + "/usr/include/c++/v1"]
    try:
        done = subprocess.run(cmd, input=b"#include <cmath>\n#include <iostream>\nfloat probe = INFINITY;\n", capture_output=True, timeout=120)
    except (OSError, subprocess.TimeoutExpired):
        return False
    return b"error" not in done.stderr + done.stdout


ENGINE_NAME = "pluss-engine.exe" if sys.platform == "win32" else "pluss-engine"
# What a Linux machine needs to build the engine, named in the message when it cannot be built there.
ENGINE_PACKAGES = ("the download carries it on Windows" if sys.platform == "win32"
                   else "macOS: brew install llvm; Ubuntu: sudo apt install libclang-cpp18-dev llvm-18-dev")


def build_engine(clang_repl, output):
    """Builds engine.cpp into `output` against the LLVM that provides clang_repl: the engine that keeps earlier cells
    when a cell throws. (True, "") when it was built, (False, why) when it could not be (the kernel then uses clang-repl)."""
    if sys.platform == "win32":
        # The installer for LLVM carries no libraries to build the engine against: the download carries it built.
        shipped = os.path.join(HERE, "windows")
        if not os.path.exists(os.path.join(shipped, "pluss-engine.exe")):
            return False, "this download carries no notebook engine for Windows"
        for name in os.listdir(shipped):
            shutil.copy2(os.path.join(shipped, name), os.path.join(os.path.dirname(output), name))
        return True, ""
    prefix = os.path.dirname(os.path.dirname(os.path.realpath(clang_repl)))
    if not os.path.exists(os.path.join(prefix, "include", "clang", "Interpreter", "Interpreter.h")):
        return False, "clang's development headers are not in %s (%s)" % (prefix, ENGINE_PACKAGES)
    compiler = os.path.join(prefix, "bin", "clang++")
    if not os.path.exists(compiler):
        compiler = shutil.which("clang++") or "c++"
    try:
        resource = subprocess.run([compiler, "-print-resource-dir"], capture_output=True, text=True, timeout=60).stdout.strip()
        library_dir = os.path.join(prefix, "lib")
        command = [compiler, "-std=c++17", "-frtti", "-O1", os.path.join(HERE, "engine.cpp"), "-I", os.path.join(prefix, "include"),
                   "-L", library_dir, "-lclang-cpp", "-lLLVM", "-Wl,-rpath," + library_dir,
                   '-DPLUSS_RESOURCE_DIR="%s"' % resource, "-o", output]
        done = subprocess.run(command, capture_output=True, text=True, timeout=600)
    except (OSError, subprocess.TimeoutExpired) as error:
        return False, str(error)
    if done.returncode != 0 or not os.path.exists(output):
        last = [line.strip() for line in done.stderr.splitlines() if "error" in line][:4]
        return False, ("; ".join(last) if last else "the build failed") + " (%s)" % ENGINE_PACKAGES
    return True, ""


VSCODE_EXTENSION_ID = "plussii.pluss-notebook"


def code_command():
    """VS Code's command-line tool: on the PATH, or inside the app where macOS installs it."""
    found = shutil.which("code")
    if found:
        return found
    for app in ("/Applications/Visual Studio Code.app", os.path.expanduser("~/Applications/Visual Studio Code.app")):
        candidate = os.path.join(app, "Contents", "Resources", "app", "bin", "code")
        if os.path.exists(candidate):
            return candidate
    return None


def build_vsix(output):
    """Packs the extension in vscode/ (package.json and extension.js) as a .vsix, the file VS Code installs."""
    import zipfile
    folder = os.path.join(HERE, "vscode")
    package = json.load(open(os.path.join(folder, "package.json"), encoding="utf-8"))
    manifest = (
        '<?xml version="1.0" encoding="utf-8"?>\n'
        '<PackageManifest Version="2.0.0" xmlns="http://schemas.microsoft.com/developer/vsx-schema/2011">\n'
        '  <Metadata>\n'
        '    <Identity Language="en-US" Id="%s" Version="%s" Publisher="%s"/>\n'
        '    <DisplayName>%s</DisplayName>\n'
        '    <Description xml:space="preserve">%s</Description>\n'
        '    <Properties><Property Id="Microsoft.VisualStudio.Code.Engine" Value="%s"/></Properties>\n'
        '  </Metadata>\n'
        '  <Installation><InstallationTarget Id="Microsoft.VisualStudio.Code"/></Installation>\n'
        '  <Dependencies/>\n'
        '  <Assets><Asset Type="Microsoft.VisualStudio.Code.Manifest" Path="extension/package.json" Addressable="true"/></Assets>\n'
        '</PackageManifest>\n') % (package["name"], package["version"], package["publisher"], package["displayName"],
                                     package["description"], package["engines"]["vscode"])
    types = ('<?xml version="1.0" encoding="utf-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
             '<Default Extension=".json" ContentType="application/json"/><Default Extension=".js" ContentType="application/javascript"/>'
             '<Default Extension=".vsixmanifest" ContentType="text/xml"/></Types>\n')
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("[Content_Types].xml", types)
        archive.writestr("extension.vsixmanifest", manifest)
        for name in ("package.json", "extension.js"):
            archive.write(os.path.join(folder, name), "extension/" + name)
    return output


VSCODE_EXTENSION_FILES = ("package.json", "extension.js")


def vscode_extension_state():
    """"current" when VS Code has the extension this download brings, "outdated" when it has another copy of it (an
    earlier download's), "missing" when it has none, and None when VS Code's command-line tool is not found. The copy
    VS Code has is compared file by file with this one, so a change is never missed for a version number left as it was."""
    code = code_command()
    if code is None:
        return None
    try:
        listed = subprocess.run([code, "--list-extensions", "--show-versions"], capture_output=True, text=True,
                                timeout=120).stdout
    except (OSError, subprocess.TimeoutExpired):
        return None
    version = next((line.split("@", 1)[1] for line in listed.lower().split()
                    if line.startswith(VSCODE_EXTENSION_ID + "@")), None)
    if version is None:
        return "missing"
    bundled = os.path.join(HERE, "vscode")
    folders = [os.environ.get("VSCODE_EXTENSIONS", ""), os.path.join(os.path.expanduser("~"), ".vscode", "extensions")]
    for folder in filter(None, folders):
        installed = os.path.join(folder, "%s-%s" % (VSCODE_EXTENSION_ID, version))
        if os.path.isdir(installed):
            for name in VSCODE_EXTENSION_FILES:
                try:
                    with open(os.path.join(installed, name), "rb") as a, open(os.path.join(bundled, name), "rb") as b:
                        if a.read() != b.read():
                            return "outdated"
                except OSError:
                    return "outdated"
            return "current"
    # Its folder is somewhere else: the version number is all there is to compare.
    with open(os.path.join(bundled, "package.json")) as handle:
        return "current" if json.load(handle).get("version") == version else "outdated"


def vscode_extension_installed():
    """True when VS Code has this download's extension, False when it has none or an older copy, None when it cannot
    be asked."""
    state = vscode_extension_state()
    return None if state is None else state == "current"


def install_vscode_extension():
    """Builds and installs the PlussII Notebook extension; (True, "") or (False, why)."""
    code = code_command()
    if code is None:
        return False, "VS Code's command-line tool (code) was not found"
    vsix = build_vsix(os.path.join(os.path.expanduser("~"), ".pluss", "vscode", "pluss-notebook.vsix"))
    try:
        done = subprocess.run([code, "--install-extension", vsix, "--force"], capture_output=True, text=True, timeout=300)
    except (OSError, subprocess.TimeoutExpired) as error:
        return False, str(error)
    return (done.returncode == 0, "" if done.returncode == 0 else (done.stderr or done.stdout).strip())


def find_sysroot(clang_repl):
    """On macOS, the newest SDK of the Command Line Tools that this clang-repl can read."""
    if sys.platform != "darwin" or not clang_repl:
        return ""
    folder = "/Library/Developer/CommandLineTools/SDKs"
    if not os.path.isdir(folder):
        return ""
    names = sorted((n for n in os.listdir(folder) if n.startswith("MacOSX") and n.endswith(".sdk") and n != "MacOSX.sdk"), reverse=True)
    for name in names + ["MacOSX.sdk"]:
        path = os.path.join(folder, name)
        if os.path.exists(path) and sysroot_works(clang_repl, path):
            return path
    return ""


def kernel_follow_current():
    import kernel_follow
    folder = kernel_follow.current_download()
    return os.path.realpath(folder) if folder else ""


def stable_launcher():
    """Copy kernel_follow.py to ~/.pluss/kernel/pluss_kernel.py, the one program every following kernel runs, and give back
    its path. It holds no path into a download (it asks which one is in use each time it starts), so a newer copy of it
    only ever replaces an older one."""
    folder = os.path.join(os.path.expanduser("~"), ".pluss", "kernel")
    os.makedirs(folder, exist_ok=True)
    target = os.path.join(folder, KERNEL_SCRIPT)
    shutil.copyfile(os.path.join(HERE, "kernel_follow.py"), target)
    return target


def kernel_spec(name, prefix, clang_repl, sysroot, extra_flags, pin):
    """What kernel.json holds. A following kernel names no download: only the tools it needs (clang-repl, the SDK and flags),
    which belong to the machine and not to a download. A pinned one adds PLUSS_PIN, the download it stays on."""
    import kernel_follow
    env = {
        "PLUSS_CLANG_REPL": clang_repl,
        "PLUSS_SYSROOT": sysroot,
        "PLUSS_EXTRA_FLAGS": extra_flags,
        "PLUSS_KERNEL_NAME": name,
    }
    if pin:
        env["PLUSS_PIN"] = os.path.realpath(prefix)
    # Built here, now, so the first cell does not wait for it (and a failure is shown by the installer, not by an editor).
    library, engine = kernel_follow.make(prefix, clang_repl)
    print("the notebook library for this download is ready (%s)" % library)
    if engine:
        print("built the notebook engine (a cell that throws keeps the variables of earlier cells)")
    else:
        print("could not build the notebook engine, so clang-repl runs the cells and a cell that throws restarts it (%s)" % ENGINE_PACKAGES)
        try:
            with open(os.path.join(os.path.dirname(library), "engine_error.txt"), encoding="utf-8") as handle:
                print("  why: " + handle.read().strip()[:1500])
        except OSError:
            pass
    return {
        "argv": [sys.executable, stable_launcher(), "-f", "{connection_file}"],
        "display_name": name,  # one name: the one Jupyter knows the kernel by is the one it shows
        "language": KERNEL_LANGUAGE,
        "env": env,
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--prefix", default=os.path.abspath(os.path.join(HERE, "..", "..", "..")), help="the extracted PlussII download (default: the one this script came with)")
    parser.add_argument("--clang-repl", default=find_clang_repl(), help="path to clang-repl")
    parser.add_argument("--sysroot", default=None, help="SDK to compile against (macOS)")
    parser.add_argument("--extra-flags", default="-DACCELERATE_NEW_LAPACK" if sys.platform == "darwin" else "")
    parser.add_argument("--pin", action="store_true", help="keep this kernel on this download; by default a kernel follows the download `pluss setup` chose")
    parser.add_argument("--user", action="store_true", help="install for the current user (default)")
    parser.add_argument("--yes", action="store_true", help="also add the VS Code setting that turns on completions, without asking")
    parser.add_argument("name", nargs="?", default=None, help="the kernel's name, which Jupyter and VS Code also show; to keep several side by side (default: %s)" % KERNEL_NAME)
    parser.add_argument("--name", dest="flag_name", default=None, help="the same as giving the name on its own")
    args = parser.parse_args()
    if args.name and args.flag_name and args.name.lower() != args.flag_name.lower():
        sys.exit("Two names were given ('%s' and --name '%s'): give one." % (args.name, args.flag_name))
    args.name = (args.name or args.flag_name or KERNEL_NAME).lower()
    if not NAME_PATTERN.match(args.name):
        sys.exit("'%s' cannot be a kernel's name: use letters, digits, '.', '_' and '-', starting with a letter or a digit." % args.name)
    if args.sysroot is None:
        args.sysroot = find_sysroot(args.clang_repl)
    if not args.clang_repl:
        sys.exit("clang-repl was not found. Install LLVM (macOS: brew install llvm; Ubuntu: sudo apt install clang) or pass --clang-repl.")
    if not os.path.isdir(os.path.join(args.prefix, "include", "pluss")):
        sys.exit("%s does not look like a PlussII download (no include/pluss); pass --prefix." % args.prefix)
    try:
        from jupyter_client.kernelspec import KernelSpecManager
        import ipykernel  # noqa: F401
    except ImportError:
        sys.exit("The notebook kernel needs Jupyter's Python packages: run  %s -m pip install ipykernel jupyter_client  and try again." % sys.executable)

    work = tempfile.mkdtemp(prefix="pluss_kernel_")
    spec_dir = os.path.join(work, args.name)
    os.makedirs(spec_dir)
    spec = kernel_spec(args.name, args.prefix, args.clang_repl, args.sysroot, args.extra_flags, args.pin)
    with open(os.path.join(spec_dir, "kernel.json"), "w") as handle:
        json.dump(spec, handle, indent=2)
    path = KernelSpecManager().install_kernel_spec(spec_dir, kernel_name=args.name, user=True)
    print("installed the kernel '%s' at %s" % (args.name, path))
    print("It %s.\nOpen Jupyter or VS Code and pick the kernel '%s'.\n"
          % ("stays on this download" if args.pin else "follows the download `pluss setup` chose (a newer download needs no new kernel)", args.name))
    if not args.pin and kernel_follow_current() != os.path.realpath(args.prefix):
        print("Note: `pluss setup` has not chosen this download%s, so this kernel runs %s. Run  %s setup  to follow this one.\n"
              % ("" if kernel_follow_current() else " yet", kernel_follow_current() or "nothing", os.path.join(args.prefix, "bin", "pluss")))
    # Earlier installers kept one library for every kernel in ~/.pluss; once no kernel uses it, it is only taking room.
    in_use = {(spec.env or {}).get("PLUSS_LIBRARY") for _, spec in pluss_kernels()}
    for suffix in (".dylib", ".so", ".dll"):
        old_library = os.path.join(os.path.expanduser("~"), ".pluss", ("pluss_all" if suffix == ".dll" else "libpluss_all") + suffix)
        if os.path.exists(old_library) and old_library not in in_use:
            os.remove(old_library)
    # The same checks as `pluss kernel check`. VS Code needs one setting to ask the kernel for completions; it is added
    # only when --yes was given or the answer to the question is yes.
    import kernel_check
    fix = args.yes
    missing = kernel_check.editors_missing_setting()
    extension = vscode_extension_state()
    without_extension = extension in ("missing", "outdated")
    if (missing or without_extension) and not fix and sys.stdin.isatty():
        wanted = []
        if missing:
            wanted.append("the setting %s (completions for C++ cells)" % kernel_check.SETTING)
        if without_extension:
            wanted.append("%s PlussII Notebook extension (underlines errors in cells as you type)"
                          % ("this download's copy of the" if extension == "outdated" else "the"))
        answer = input("VS Code needs %s.\nAdd %s now? [y/N] " % (" and ".join(wanted), "them" if len(wanted) > 1 else "it"))
        fix = answer.strip().lower() in ("y", "yes")
    kernel_check.run_checks(args.prefix, fix=fix, name=args.name)


if __name__ == "__main__":
    main()

"""The program a following PlussII kernel starts: it finds the download in use, makes what that download needs, and runs it.

A kernel that follows is registered once, with this file as its program (a copy at ~/.pluss/kernel/pluss_kernel.py) and
no path into any download. Each time it starts it asks which download is in use, the way a terminal does:

    1. PLUSS_PIN in the kernel's registration, if the kernel was pinned to one download;
    2. otherwise ~/.pluss/current, which `pluss setup` writes.

The shared library and the notebook engine are built from that download's files into ~/.pluss/libs/<stamp>, where the
stamp says which build they came from; every kernel following the same download uses the same folder, and a newer
download gets a new folder, built once (by `pluss update`, or by the first kernel that starts on it). A kernel that
starts on a download different from the one it last started on says so in its banner.

Nothing here is specific to how a download got where it is: a zip, `pluss update`, the install script and a source build
are the same folder to it.
"""
import hashlib
import os
import platform
import runpy
import subprocess
import sys
import time

LIBRARY = "pluss_all.dll" if sys.platform == "win32" else "libpluss_all." + ("dylib" if sys.platform == "darwin" else "so")
ENGINE = "pluss-engine.exe" if sys.platform == "win32" else "pluss-engine"


def pluss_home():
    return os.path.join(os.path.expanduser("~"), ".pluss")


def is_download(folder):
    return bool(folder) and os.path.isdir(os.path.join(folder, "include", "pluss"))


def current_download():
    """The download `pluss setup` last chose, or "" when none was (or it is gone)."""
    try:
        with open(os.path.join(pluss_home(), "current"), encoding="utf-8") as handle:
            folder = handle.readline().strip()
    except OSError:
        return ""
    return folder if is_download(folder) else ""


def download_for(pin):
    """(folder, why not) for a kernel pinned to `pin` or, with no pin, following the current download."""
    if pin:
        return (pin, "") if is_download(pin) else ("", "the download this kernel is pinned to is gone (%s)" % pin)
    folder = current_download()
    if folder:
        return folder, ""
    return "", ("no PlussII download is set up, or the one that was is gone: run  <download>/bin/pluss setup  "
                "from the download you want, then restart the kernel")


def label(prefix):
    """"0.0.7 steady"-style words for a download, read from its own header."""
    version = channel = ""
    try:
        with open(os.path.join(prefix, "include", "pluss", "version.h"), encoding="utf-8", errors="replace") as handle:
            for line in handle:
                words = line.split()
                if len(words) >= 3 and words[1] == "PLUSS_VERSION_STRING":
                    version = words[2].strip('"')
                elif len(words) >= 3 and words[1] == "PLUSS_RELEASE_CHANNEL":
                    channel = words[2].strip('"')
    except OSError:
        pass
    return (version + (" " + channel if channel else "")).strip() or os.path.basename(prefix.rstrip("/\\"))


def stamp(prefix):
    """Which build a download is: its version header and what is in its lib folder (name, size, time). A source build
    has no release number, so what it holds is what tells builds apart."""
    digest = hashlib.sha1()
    try:
        with open(os.path.join(prefix, "include", "pluss", "version.h"), "rb") as handle:
            digest.update(handle.read())
    except OSError:
        pass
    for root, _, names in os.walk(os.path.join(prefix, "lib")):
        for name in sorted(names):
            if name.endswith((".a", ".dylib", ".so", ".lib", ".dll")):
                info = os.stat(os.path.join(root, name))
                digest.update(("%s|%d|%d\n" % (os.path.relpath(os.path.join(root, name), prefix), info.st_size, info.st_mtime_ns)).encode())
    return digest.hexdigest()[:16]


def notebook_folder(prefix):
    """Where the download keeps the notebook programs (this folder, when run from a source tree)."""
    packaged = os.path.join(prefix, "share", "pluss", "notebook")
    return packaged if os.path.isdir(packaged) else os.path.dirname(os.path.abspath(__file__))


def libs_folder():
    return os.path.join(pluss_home(), "libs")


def made_folder(prefix):
    return os.path.join(libs_folder(), stamp(prefix))


def ready(prefix):
    folder = made_folder(prefix)
    return os.path.exists(os.path.join(folder, LIBRARY))


def make(prefix, clang_repl, say=print):
    """Build the shared library and the engine for `prefix` unless they are there; returns (library, engine or "").
    Two kernels starting together build once: one makes a lock folder and the other waits for the result."""
    folder = made_folder(prefix)
    library = os.path.join(folder, LIBRARY)
    engine = os.path.join(folder, ENGINE)
    if os.path.exists(library):
        return library, engine if os.path.exists(engine) else ""
    os.makedirs(libs_folder(), exist_ok=True)
    lock = folder + ".building"
    waited_from = time.time()
    while True:
        try:
            os.mkdir(lock)
            break
        except FileExistsError:
            if os.path.exists(library):
                return library, engine if os.path.exists(engine) else ""
            if time.time() - waited_from > 1800 or time.time() - os.path.getmtime(lock) > 3600:  # a builder that died
                try:
                    os.rmdir(lock)
                except OSError:
                    pass
                waited_from = time.time()
            time.sleep(2)
    try:
        if os.path.exists(library):
            return library, engine if os.path.exists(engine) else ""
        work = folder + ".%d.tmp" % os.getpid()
        os.makedirs(work, exist_ok=True)
        notebook = notebook_folder(prefix)
        say("PlussII: preparing the notebook library for %s (once for this download)" % label(prefix))
        subprocess.run([sys.executable, os.path.join(notebook, "make_library.py"), prefix, os.path.join(work, LIBRARY)],
                       check=True, stdout=subprocess.DEVNULL)
        built = False
        why = ""
        if clang_repl:
            sys.path.insert(0, notebook)
            try:
                import install_kernel
                built, why = install_kernel.build_engine(clang_repl, os.path.join(work, ENGINE))
            except Exception as error:  # without the engine a cell that throws restarts clang-repl; the kernel still works
                built, why = False, str(error)
            finally:
                sys.path.remove(notebook)
        if not built and why:
            with open(os.path.join(work, "engine_error.txt"), "w", encoding="utf-8") as handle:
                handle.write(why + "\n")
        if os.path.isdir(folder):
            import shutil
            shutil.rmtree(folder, ignore_errors=True)
        os.replace(work, folder)
        return library, engine if built and os.path.exists(engine) else ""
    finally:
        try:
            os.rmdir(lock)
        except OSError:
            pass


def seen_file(name):
    return os.path.join(pluss_home(), "kernel", "seen", name or "pluss")


def note_change(name, prefix):
    """"" the first time and when nothing changed; otherwise one line naming the old and the new download."""
    here = "%s|%s" % (stamp(prefix), label(prefix))
    path = seen_file(name)
    before = ""
    try:
        with open(path, encoding="utf-8") as handle:
            before = handle.read().strip()
    except OSError:
        pass
    try:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(here + "\n")
    except OSError:
        pass
    if before and before != here:
        return "PlussII changed: %s -> %s" % (before.split("|", 1)[-1], label(prefix))
    return ""


def main():
    pin = os.environ.get("PLUSS_PIN", "")
    prefix, why = download_for(pin)
    if not prefix:
        sys.stderr.write("PlussII kernel: " + why + "\n")
        sys.exit(1)
    library, engine = make(prefix, os.environ.get("PLUSS_CLANG_REPL", ""), lambda line: sys.stderr.write(line + "\n"))
    os.environ["PLUSS_INCLUDE"] = os.path.join(prefix, "include")
    os.environ["PLUSS_LIBRARY"] = library
    os.environ["PLUSS_ENGINE"] = engine
    if not pin:
        os.environ["PLUSS_NOTE"] = note_change(os.environ.get("PLUSS_KERNEL_NAME", ""), prefix)
    script = os.path.join(notebook_folder(prefix), "pluss_kernel.py")
    if not os.path.exists(script):
        sys.stderr.write("PlussII kernel: %s has no notebook kernel (%s)\n" % (prefix, script))
        sys.exit(1)
    sys.path.insert(0, os.path.dirname(script))
    sys.argv[0] = script
    runpy.run_path(script, run_name="__main__")


if __name__ == "__main__":
    main()

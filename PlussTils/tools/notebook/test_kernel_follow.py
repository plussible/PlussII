"""Checks for kernel_follow.py that need neither Jupyter nor clang-repl: which download a kernel runs, when what it needs
is made again, and what it says when the download changed.

    python3 test_kernel_follow.py
"""
import os
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

failures = []


def check(name, ok, detail=""):
    print("%-4s %s" % ("ok" if ok else "FAIL", name))
    if not ok:
        failures.append(name)
        print("     ", detail)


def fake_download(root, name, version, size):
    """A folder laid out like a download, whose make_library.py writes a file instead of linking anything."""
    prefix = os.path.join(root, name)
    os.makedirs(os.path.join(prefix, "include", "pluss"))
    os.makedirs(os.path.join(prefix, "lib"))
    os.makedirs(os.path.join(prefix, "share", "pluss", "notebook"))
    with open(os.path.join(prefix, "include", "pluss", "version.h"), "w") as handle:
        handle.write('#define PLUSS_VERSION_STRING "%s"\n#define PLUSS_RELEASE_CHANNEL "steady"\n' % version)
    with open(os.path.join(prefix, "lib", "libpluss.a"), "wb") as handle:
        handle.write(b"x" * size)
    with open(os.path.join(prefix, "share", "pluss", "notebook", "make_library.py"), "w") as handle:
        handle.write("import sys\nopen(sys.argv[2], 'w').write(sys.argv[1])\n")
    return prefix


def main():
    home = tempfile.mkdtemp(prefix="pluss_follow_")
    os.environ["HOME"] = home
    os.environ["USERPROFILE"] = home
    import kernel_follow as kf

    old = fake_download(home, "old", "0.0.6", 10)
    new = fake_download(home, "new", "0.0.7", 20)
    os.makedirs(os.path.join(home, ".pluss"))

    check("with nothing set up there is no download", kf.current_download() == "")
    folder, why = kf.download_for("")
    check("and the kernel says what to run", folder == "" and "setup" in why, why)

    with open(os.path.join(home, ".pluss", "current"), "w") as handle:
        handle.write(old + "\n")
    check("a kernel follows what setup chose", kf.download_for("")[0] == old)
    check("a pinned kernel stays on its download", kf.download_for(new)[0] == new)
    check("a pin to a download that is gone is reported", kf.download_for(os.path.join(home, "gone"))[0] == "")

    check("a download is labelled by its own header", kf.label(old) == "0.0.6 steady", kf.label(old))
    check("two downloads have two stamps", kf.stamp(old) != kf.stamp(new))
    check("a stamp does not change by itself", kf.stamp(old) == kf.stamp(old))

    library, engine = kf.make(old, "")
    check("the library is made once, for the download", os.path.exists(library) and open(library).read() == old, library)
    check("without clang-repl there is no engine", engine == "")
    before = os.stat(library).st_mtime_ns
    again, _ = kf.make(old, "")
    check("it is not made again", again == library and os.stat(again).st_mtime_ns == before)

    with open(os.path.join(home, ".pluss", "current"), "w") as handle:
        handle.write(new + "\n")
    check("setup in another download moves every kernel", kf.download_for("")[0] == new)
    other, _ = kf.make(new, "")
    check("the new download gets its own library; the old one is kept", other != library and os.path.exists(library) and os.path.exists(other))
    check("a stamp folder is the only thing in the libs folder per download", sorted(os.listdir(kf.libs_folder())) == sorted({kf.stamp(old), kf.stamp(new)}), os.listdir(kf.libs_folder()))

    check("the first start says nothing", kf.note_change("research", old) == "")
    check("the next start on the same download says nothing", kf.note_change("research", old) == "")
    said = kf.note_change("research", new)
    check("a start on another download names both", "0.0.6 steady" in said and "0.0.7 steady" in said, said)
    check("and says it once", kf.note_change("research", new) == "")
    check("each kernel keeps its own record", kf.note_change("finance", new) == "")

    # The library is rebuilt when what is in the download changes (a source build rebuilt in place).
    with open(os.path.join(new, "lib", "libpluss.a"), "wb") as handle:
        handle.write(b"y" * 33)
    check("a rebuilt download is a new build", not kf.ready(new))

    if failures:
        print("\n%d failed" % len(failures))
        return 1
    print("\nall passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())

import glob
import os


def runtime_libraries():
    """The C++ runtime DLLs of the newest Visual Studio, by full path (a temporary probe)."""
    folders = sorted(glob.glob(r"C:\Program Files\Microsoft Visual Studio\2022\*\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT"))
    folder = folders[-1] if folders else r"C:\Windows\System32"
    names = ["vcruntime140", "vcruntime140_1", "msvcp140", "msvcp140_1", "msvcp140_2", "msvcp140_atomic_wait"]
    return [r"C:\Windows\System32\ucrtbase.dll"] + [os.path.join(folder, n + ".dll") for n in names]

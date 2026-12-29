# Environment variables

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss help environment` lists the variables `pluss` reads. None is needed: each changes one default.

## Usage

```text
pluss help environment
```

## The variables

| Variable | Meaning | When to set it |
|---|---|---|
| `CXX` | the C++ compiler (on Windows `clang++`) | a compiler other than the one found first. `--compiler` on the command line wins over it, and it wins over `compiler` in `plussmap.toml` |
| `CXXFLAGS`, `LDFLAGS` | words added to every compile, or every link; an optimisation level in `CXXFLAGS` (`-O2` and the like) is left out, because the profile sets it (`--profile`, or a `[profile.name]` with `flags`), and `pluss` says so once | a switch you want everywhere |
| `PLUSS_CACHE_DIR` | where builds, documentation and kept failures are stored; by default the system's cache folder for the user | a disk with room, or a clean slate |
| `PLUSS_DEPS` | a folder of third-party libraries, used instead of the project's `[pack]` | libraries you built yourself |
| `CMAKE_PREFIX_PATH` | where libraries installed elsewhere are, such as an environment's folder | libraries found by `pkg-config` or by name |
| `PLUSS_PREFIX` | one folder where libraries are installed: a name in `deps` that is no target and has no `[dependency]` table is discovered there, when `plussmap.toml` has no `prefix` under `[project]` (the file's own `prefix` wins) | the folder is the machine's, and the file should not name it |
| `PKG_CONFIG_PATH` | folders of `.pc` files, searched besides each library's own `lib/pkgconfig` | a library whose `.pc` file is kept elsewhere |
| `CC`, `CFLAGS` | the C compiler and extra flags, for the C sources of a project (`CXX` and `CXXFLAGS` are for C++) | a project that has C files |
| `XDG_CACHE_HOME` | on Linux, where the cache goes when `PLUSS_CACHE_DIR` is not set (then `~/.cache/pluss`) | a disk with room |
| `HOME`, `USERPROFILE` | the user's folder: `~/.pluss`, the cache folder on macOS, and where [`pluss setup`](cli-setup.md) looks for the shell's startup file | a user whose folder is not the usual one |
| `SHELL`, `ZDOTDIR` | which startup file `pluss setup` adds its `PATH` line to (macOS and Linux) | a shell whose startup file is somewhere else |
| `PLUSS_NVCC` | the CUDA compiler for a program that needs one; otherwise `CUDA_HOME`, `CUDA_PATH` or `CUDA_ROOT` followed by `/bin/nvcc`, then `nvcc` on `PATH`, then `/usr/local/cuda` | a toolkit in an unusual place |
| `PLUSS_CUDNN_ROOT` | where cuDNN is; otherwise `CUDNN_ROOT`, `CUDNN_PATH`, `CUDNN_HOME`, a folder of `CPATH` that has `cudnn.h`, then `/usr` | a cuDNN in an unusual place |
| `PLUSS_ASK_HOME` | the folder that holds `bin/` and `share/pluss/docs/`, for the command-only build of `pluss ask` | a copy of `pluss ask` without the rest of the download |
| `PLUSS_USE_CMAKE=1` | build programs with CMake | a folder that has only a `CMakeLists.txt` |
| `PLUSS_CMAKE_ARGS` | extra arguments for the CMake configure step; also selects CMake | the same |
| `PLUSS_ASK_PROVIDER`, `PLUSS_ASK_MODEL`, `PLUSS_ASK_OLLAMA_URL`, `OPENAI_API_KEY` | the provider, the model, a local model's address and the key for [`pluss ask`](cli-ask.md) | so that every `ask` uses the same model |
| `PLUSS_DOCS_DIR` | a folder of documentation sources for [`pluss doc`](cli-doc.md) | reading pages you are editing |
| `PLUSS_PREFIX` | the PlussII download to read, when `pluss` is not inside one | a `pluss` copied elsewhere |
| `PLUSS_PYTHON` | the Python that [`pluss kernel`](cli-kernel.md) uses | a Python other than the first one found |
| `PLUSS_NO_CHRONICLE=1` | keep no record of failures | when nothing may be written about a run |
| `PLUSS_NO_UPDATE_CHECK=1` | never ask whether a newer release exists | machines without a network, scripts |
| `PLUSS_NOTEBOOK=1` | set by `pluss` itself, not by you, for a program started by `pluss run --report` or by a notebook kernel: tables and plots are handed back as HTML and SVG instead of opening windows | reading it in your own program, to tell the two apart |
| `PLUSS_RELEASE_CHANNEL` | the channel name that [`pluss package`](cli-package.md) records | building a download of your own |

The examples below use a small project in `examples/tils/cli/envs` and cover the variables that change what a command prints.

`plussmap.toml`:

```toml
[project]
name = "envs"

[target.hello]
sources = ["hello.cpp"]

[target.crash]
sources = ["crash.cpp"]

[target.shout]
sources = ["shout.cpp"]
```

`hello.cpp`:

```cpp
#include <iostream>

int main() { std::cout << "hello" << std::endl; }
```

`shout.cpp`:

```cpp
#include <iostream>

int main() {
#ifdef LOUD
  std::cout << "LOUD" << std::endl;
#else
  std::cout << "quiet" << std::endl;
#endif
}
```

`crash.cpp`:

```cpp
int main() { return 3; }
```

## Examples

### Example 1: Where the build goes

`PLUSS_CACHE_DIR` moves the cache. The first command builds into `cache` here, so nothing else on the machine is touched.

```bash
PLUSS_CACHE_DIR=cache pluss run --target hello 2>/dev/null
```

```text
hello
```

```bash
test -d cache && echo "the build is in ./cache"
```

```text
the build is in ./cache
```

### Example 2: Flags for the compiler

`CXXFLAGS` is added to every compile. The same program prints a different word.

```bash
pluss run --target shout 2>/dev/null
```

```text
quiet
```

```bash
CXXFLAGS=-DLOUD pluss run --target shout 2>/dev/null
```

```text
LOUD
```

### Example 3: A compiler that is not there

`CXX` names the compiler. One that cannot be run is reported before anything is built.

```bash
CXX=/no/such/compiler pluss run --target hello
```

```text
pluss: no C++ compiler: '/no/such/compiler' does not run (set CXX to one that does)
```

### Example 4: Failures that are kept, and failures that are not

A program that ends with a failure is recorded by default; `PLUSS_NO_CHRONICLE=1` keeps no record.

```bash
pluss run --target crash >/dev/null 2>&1; pluss chronicle --list | sed 's/^\([0-9]*\)\. [^ ]* /\1. /'
```

```text
1.  pluss run --target crash
   The command ended with exit code 3.
```

```bash
PLUSS_NO_CHRONICLE=1 pluss run --target crash >/dev/null 2>&1; pluss chronicle --list
```

```text
No failures are kept on this machine.
```

### Example 5: No question about newer releases

`PLUSS_NO_UPDATE_CHECK=1` makes `pluss version` print the version line only and ask nothing.

```bash
PLUSS_NO_UPDATE_CHECK=1 pluss version
```

```text
0.0.7 development
```

### Example 6: the list itself

```bash
pluss help environment
```

```text
Environment variables pluss reads

BUILDING
  CXX, CXXFLAGS, LDFLAGS     the C++ compiler and extra flags (on Windows the compiler is clang++)
  PLUSS_CACHE_DIR            where builds, documentation and kept failures are cached
                             (default: ~/Library/Caches/pluss on macOS, ~/.cache/pluss on Linux,
                             %LOCALAPPDATA%\pluss\cache on Windows)
  PLUSS_DEPS                 a folder of third-party libraries to use instead of the project's [pack]
  CMAKE_PREFIX_PATH          where libraries installed elsewhere are, such as a conda environment
  PLUSS_USE_CMAKE=1          build programs with CMake
  PLUSS_CMAKE_ARGS           extra arguments for the CMake configure step (also selects CMake)

ASK
  PLUSS_ASK_PROVIDER         ollama or openai
  PLUSS_ASK_MODEL            the model
  PLUSS_ASK_OLLAMA_URL       a local Ollama address
  OPENAI_API_KEY             your key, for the openai provider

OTHER
  PLUSS_DOCS_DIR             a folder of documentation sources for pluss doc to read
  PLUSS_PREFIX               the PlussII download to read, when pluss is not inside one
  PLUSS_PYTHON               the Python used by pluss kernel
  PLUSS_NO_CHRONICLE=1       keep no record of failures
  PLUSS_RELEASE_CHANNEL      the channel name pluss package records
```

## See also

[`pluss help`](cli-help.md) · [`pluss version`](cli-version.md) · [`pluss chronicle`](cli-chronicle.md) · [`pluss doctor`](cli-doctor.md)

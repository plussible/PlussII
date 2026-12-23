# The pluss command

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[Back to PlussTils](../index.md) · [pluss Command Reference](../api/cli.md) · [PlussTils Core Manual](core.md)

`pluss` is a command in the `bin` folder of a PlussII download. It builds and runs C++ programs and projects against that download, tests and packages them, checks the build environment, and manages notebook kernels. A C++20 compiler is all you need besides the download: `pluss` compiles and links for you, without CMake. The one exception is a folder that is described only by a `CMakeLists.txt`, which is built with CMake. Kernel commands also need Python 3.

This guide explains how the pieces fit together. The [command reference](../api/cli.md) has a page for every command, each with worked examples and their output.

## How it works

The command finds everything from where it sits, so it works wherever the download was unpacked. Put the `bin` folder on your path, or call it by its full path.

| Command | What it does |
|---|---|
| `pluss run . [--target name] [-- arguments]` | configures the project in the current folder, builds the selected executable and its dependencies, then runs it; if exactly one executable exists, `--target` is optional |
| `pluss run path/to/project --target name` | runs an executable from a project in another folder |
| `pluss build . [--target name]` | builds a whole project or one named target without running it |
| `pluss run program.cpp [more.cpp ...] [-- arguments]` | builds each program (a file with `int main()`) against this PlussII and runs them one after another; the implementation of each local header a program includes, with quotes or angle brackets (beside the header, or in the `src/` folder that mirrors `include/`), is built with it |
| `pluss run --parallel a.cpp b.cpp` | builds the programs, then runs them at the same time; each one's output is printed whole, in the order named, under its name and exit code |
| `pluss test [name ...]` | builds and runs the tests of the project here |
| `pluss init [folder]` | writes the `plussmap.toml` that a folder's layout stands for |
| `pluss package` | lays out and zips a download of your own |
| `pluss setup` | makes `pluss` a command in every new terminal |
| `pluss run --report file.cpp` | runs the program and also writes `file-report.html`: everything it printed, and every table and plot it showed, in order, with its source (`--report=page.html` names the page) |
| `pluss check file.cpp [--json]` | builds without running and lists the compiler's and linker's errors (`--json` as data; `-` reads the code from standard input) |
| `pluss update` | downloads the newest release after asking, checks it, installs it in `~/.pluss/sdk/<channel>` and makes `pluss` run it (see [`pluss update`](../api/cli-update.md)) |
| `pluss doc name` | prints a method's signatures, what it does and an example, or every member of a type, with no network (see [`pluss doc`](../api/cli-doc.md)) |
| `pluss ask "question"` | finds documented methods and examples; with your configured model, generates a sourced answer ([details](../api/cli-ask.md)) |
| `pluss chronicle [N]` | explains the last failed `run`, `check`, `build` or `test` (or text piped in with `-`): what happened, where to look first, whose problem it is, and where to begin; writes it to `pluss-chronicle.md`; nothing is sent anywhere (see [`pluss chronicle`](../api/cli-chronicle.md)) |
| `pluss new name` | creates a project folder with a `plussmap.toml`, a `main.cpp`, a `.gitignore`, a short README, and a `CMakeLists.txt` with a preset that points at this download for those who build with CMake |
| `pluss doctor` | builds and runs a test program against this download, and says what is missing if it cannot |
| `pluss kernel install [name]` | registers a notebook kernel for Jupyter and VS Code, under a name of your own if you give one (the name is also what they show) (see "Notebooks (preview)") |
| `pluss kernel check [--name name] [--fix] [notebook ...]` | checks a kernel and VS Code, and the notebooks named |
| `pluss kernel list` | the installed kernels: each one's name and the path it runs from, marked `(missing)` when that path is gone |
| `pluss kernel rename old new` | gives a kernel another name, without building anything again |
| `pluss kernel remove name [name ...]` | unregisters the kernels named and deletes their shared libraries; nothing is removed if one is not installed |
| `pluss kernel clean [--yes]` | removes, after asking, the kernels whose download or library is gone and the library folders no kernel uses |
| `pluss kernel prepare` | makes what the kernels need from the download in use |
| `pluss kernel purge [--yes]` | removes every PlussII kernel, after asking |
| `pluss version` | prints the version and channel |

`run`, `build`, and `check` accept the common build options below. Single-file `run` additionally accepts `--parallel` and `--report`; `check` additionally accepts `--json`.

| Option | Meaning |
|---|---|
| `--release` or `--debug` | the build type; the default is `RelWithDebInfo`, which keeps the stack traces that errors print readable |
| `--verbose` | show the build output instead of only showing it when the build fails |
| `--clean` | discard the cached build and start again |
| `--jobs N` | how many files to compile at once; the default is the number of cores, at most eight for programs and four for project folders |
| `--build-dir path` | in project mode, use an existing build directory instead of the Pluss cache; useful when a large project already has a configured build |

`pluss help` lists the commands, and `pluss version` prints the version and release channel. A source file ends in `.cpp`, `.cc`, or `.cxx`. Files named before the first program argument are treated as separate programs, each with its own `main()`. Put `--` before program arguments when an argument looks like a command option or source filename.

What `run` does for you:

- **One build folder per download.** Every program you run is a target of one project kept in your cache folder, and they all share a precompiled header of `<pluss/pluss.h>`. The first program pays for reading PlussII's headers; the ones after it do not.
- **No work when nothing changed.** A program that has not changed since it was last built runs at once, without calling the build tool. A program that has changed is compiled again; the decision is made from the content of the files, not only their times, so a file you save and run again within the same second is never mistaken for an unchanged one.
- **The program is yours.** It runs in your current folder, receives the arguments after the file (or after `--`), and its exit code is `pluss`'s exit code.

For a project directory, the command reads the project's declared targets, selects an executable, builds its dependencies, and finds the output path from the build system's target graph. If there are several executable targets, it lists their names and asks for `--target`; it does not choose one silently. `pluss build .` can build libraries and generated targets that have no `main()`. Project builds have a separate cache per project, download, and build type. This applies to a folder that has a `CMakeLists.txt` and no `plussmap.toml`: the build rules are the ones declared there, and CMake must be installed. Projects described by `plussmap.toml` (below) need no CMake.
Project builds stream compiler progress and diagnostics as they happen. Use `--jobs N` to adjust concurrency and `--verbose` to see full build commands. Native dependencies still need to be available to the project; if one is installed under a separate prefix, pass its location through `PLUSS_CMAKE_ARGS`.
For an existing large build, `pluss build . --build-dir build_cpp_env --target my_target` can reuse its compiled objects. The directory must belong to the selected source tree. Select the same build type that it was configured with, such as `--release`, so changing profiles does not trigger a full rebuild.

The cache is keyed by the extracted download and build type. `--clean` discards the cached build for that selection. When you update a header or implementation discovered alongside your program, the next run rebuilds affected targets. `--verbose` shows the build commands when you need to diagnose a configuration or compiler problem.

Set `PLUSS_CACHE_DIR` to choose a different build-cache folder.

### How a program is built

`run`, `check` and `doctor` build with the compiler alone. The download records what its libraries need (definitions, header folders, libraries, frameworks) and `pluss` reads those records.

- **Compiler.** The one named by `CXX`; otherwise `c++` from your `PATH`, and on Windows `clang++` (see below). `CXXFLAGS` and `LDFLAGS` are added to every compile and link.
- **What is rebuilt.** A source is compiled again when its text, or the text of a header it includes, has changed. Changing the flags, the compiler or the download rebuilds as well. Saving a file without changing it rebuilds nothing.
- **At once.** Sources are compiled together, up to one per core and at most eight; `--jobs N` sets the number. When several programs are named, everything they need is compiled together before the first one runs.

Set `PLUSS_USE_CMAKE=1` to build programs with CMake instead. Setting `PLUSS_CMAKE_ARGS` does the same, since only CMake reads those arguments.

**Windows.** The download is built with ClangCL, so `pluss` compiles with `clang++`: the one on your `PATH`, from LLVM, or the one Visual Studio installs with its "C++ Clang tools for Windows" component. The Visual Studio C++ build tools must be installed either way. Without a `clang++`, `pluss` stops and says how to install one; `winget install LLVM.LLVM` is one way.

## Typing `pluss` from anywhere

The one-line installer on the [download page](https://plussible.org/download) downloads PlussII and does this for
you. With a ZIP you unpacked yourself, `pluss` is a file in its `bin` folder. Set it up once, from that folder:

```bash
./pluss setup
```

On Windows, `.\pluss.exe setup` in PowerShell. Open a new terminal, and `pluss` works from every folder.

`pluss setup` adds one folder of your own, `~/.pluss/bin`, to your `PATH` and puts a pointer to the download there. It
says which file it changed. The line is added once: after unpacking a newer download somewhere else, run `setup` from
that one and only the pointer moves. `pluss setup --remove` takes the pointer and the line away and leaves the download
alone. Use `--no-path` to make the pointer and change your `PATH` yourself.

To keep the pointer somewhere other than `~/.pluss`, name a folder of your own. Its `bin` goes on the `PATH`:

```bash
./pluss setup --dir /opt/tools/pluss
```

## Projects with no build file

A folder laid out as below needs no `plussmap.toml` and no `CMakeLists.txt`. `pluss run`, `pluss build` and
`pluss test` work in it as they are.

| Folder | What `pluss` takes it to be |
| --- | --- |
| `src/` | The program. Each file with a `main()` is a program; the other files are shared by the programs and the tests. |
| `lib/<name>/` | A library called `<name>`. Source files directly in `lib/` form one more library. |
| `include/` | Headers that every part can include. |
| `tests/` | Each file with a `main()` is a test; the other files there are helpers shared by the tests. |

A file that includes a `<pluss/...>` header is enough for PlussII to be used; nothing has to declare it. For
example, a folder `weather` holding `src/main.cpp`, `lib/convert/temperature.cpp`,
`lib/convert/convert/temperature.h` and `tests/temperature_test.cpp`:

```bash
pluss run
```

```text
mean: 57.2 F
```

```bash
pluss test
```

```text
passed  temperature_test
1 of 1 tests passed
```

When the project needs something the layout cannot say, such as a shared library, a generated file or a third-party
library, write the layout out and edit it:

```bash
pluss init
```

```toml
[project]
name = "weather"

[all]
include = ["src", "lib", "lib/convert", "tests"]

[target.convert]
type = "static"
sources = ["lib/convert/**/*.cpp"]
deps = ["pluss"]

[target.weather]
sources = ["src/**/*.cpp"]
deps = ["convert", "pluss"]

[target.temperature_test]
type = "test"
sources = ["tests/temperature_test.cpp"]
deps = ["convert", "pluss"]
```

From then on `plussmap.toml` is what is built, and the folders no longer decide anything: a new library or test gets its own
table. New source files inside a folder that a pattern covers are still picked up.

A folder that has a `CMakeLists.txt` and no `plussmap.toml` is built with CMake, as before. The two files can also sit side
by side: `pluss` reads `plussmap.toml`, and CMake reads `CMakeLists.txt`.

## Projects: plussmap.toml

A project of any size is described by one file, `plussmap.toml`, at its top. It says what the targets are and what each is made of; `pluss` works out the order, builds as much at once as the machine takes, and rebuilds only what a change affects. No CMake is involved, on macOS, Linux and Windows.

The shortest one names the project and what it depends on. The targets then come from the folders:

```toml
[project]
name = "sms_intelligence"
deps = ["pluss"]
```

`src/main.cpp` and the other sources under `src/` make the program, `lib/<name>/` makes a library and each file with a
`main()` under `tests/` makes a test. `deps` under `[project]` is given to every target.

`include/` is on the include path, in this form and when you write the targets yourself. Folders below it need no entry:
a header at `include/text/clean/words.h` is included as `#include <text/clean/words.h>`.

The [project file page](../api/cli-project-file.md) has a complete example of this form. Write `[target.<name>]` tables,
as below, when a project needs more than its folders say.

| Command | What it does |
|---|---|
| `pluss run [--target name] [-- arguments]` | builds a program and what it needs, then runs it; `--target` is needed when there are several |
| `pluss build [target ...]` | builds every target that is not a test, or the ones named |
| `pluss test [name ...]` | builds the targets of type `test` (those whose name contains one of the words) and runs them, several at once; one the system kills for lack of memory runs again on its own |
| `pluss package [--out folder] [--suffix name]` | builds what `[package]` names, in the release profile, and zips it with its headers and files, into `dist/` unless told otherwise |

The commands find `plussmap.toml` in the current folder or any folder above it. After `build` and `test`, a bare word is a target or test name; write a folder as a path, such as `./tools`. `--release`, `--debug` and `--profile name` choose the build; `--with name` and `--without name` turn the project's options on and off; `--jobs N`, `--build-dir path`, `--clean`, `--verbose` and `-k` (carry on after a failure) do what they say.

```toml
[project]
name = "shop"
standard = 20

[all]                                  # added to every target
define = ["SHOP=1"]

[target.core]
type = "static"                        # executable (default), static, shared or test
sources = ["src/core/**/*.cpp"]        # * stays in one folder, ** crosses folders
exclude = ["src/core/experimental/*"]
public-include = ["include"]           # public-: also given to whatever depends on core

[target.app]
sources = ["src/app.cpp"]
deps = ["core", "pluss", "compression"]  # targets, dependencies, and "pluss" for PlussII (unless a target of yours has that name)
args = ["--data", "data"]
cwd = "."

[target.core_tests]
type = "test"
sources = ["tests/*.cpp"]
deps = ["core"]

[dependency.compression]               # something not built here
link = ["-lz"]

[dependency.tls]
pkg-config = "openssl"
version = ">=3"

[generate.version]                     # a file filled in from a template
template = "version.h.in"
output = "shop/version.h"
values = { VERSION = "1.2" }

[generate.table]                       # a file a program makes; a list of words, never a shell line
command = ["python3", "tools/table.py", "${gen}/shop/table.h"]
inputs = ["tools/table.py"]
outputs = ["shop/table.h"]

[profile.checked]
flags = ["-O1", "-g", "-fsanitize=address"]
link = ["-fsanitize=address"]
```

**Keys of a target.** `type`, `sources`, `exclude`, `deps`, `include`, `define`, `flags`, `link`, their `public-` forms, `objcxx-flags` (for `.mm` files), `standard`, `pch` (a header to precompile; targets that use `pluss` precompile it unless this is `"none"`), `args` (what `pluss run` and `pluss test` give the program; words after `--` follow them), `cwd`, `needs` (generators to run first) and `default` (`false` leaves the target out of a bare `pluss build`, `run` or `test`; name it to build it). A table such as `[target.core.macos]`, `[target.core.linux]` or `[target.core.windows]` adds to the target on that system only.

**Words that stand for something.** `${project}`, `${build}`, `${gen}` (where generated files go; it is on every target's include path), `${env:NAME}` (`${env:NAME:-text}` gives `text` when the variable is not set), `${pack}` (the folder of the project's third-party libraries, below), and `${target:name}` (the built file of a target, so a generator can run a program the project builds).

**One program for every file.** A `[programs.<group>]` table makes a target from each file that matches, so adding an example or a test is adding a file. It takes the keys of a target, with `each` in place of `sources`, and `name`, where `{file}` stands for the file's name without its ending, `{folder}` for the folder it lies in, and `{path}` for its whole path below the project with `_` in place of each `/`, which no two files share. A pattern may use `**` to reach every folder below, so one group covers the examples of a library, now and later. A pattern that matches no file yet adds nothing: `pluss` notes it each time, which also shows a mistyped one. Its `type` is `executable` or `test`.

```toml
[programs.examples]
each = ["examples/*.cpp"]
exclude = ["examples/draft_*"]
name = "example_{file}"
deps = ["core"]
default = false                        # built when named: pluss run --target example_orders

[programs.checks]
type = "test"
each = ["tests/*_test.cpp"]
deps = ["core"]
```

**Options.** An option is a part of the build that can be left out. `default` lists the systems where it is on; `[x.<option>]` adds to `[x]` when it is on, and `[x.no-<option>]` when it is off.

```toml
[option.gpu]
default = ["macos"]                    # pluss build --without gpu turns it off

[target.core.gpu]
sources = ["src/gpu/*.mm"]

[target.core.no-gpu]
sources = ["src/gpu/none.cpp"]
```

**Third-party libraries as a download.** A `[pack]` table names an archive of ready-made libraries for each system. `pluss` downloads it once, checks it, and `${pack}` stands for where it was unpacked; `PLUSS_DEPS` names a folder to use in its place. `${host}` in the address is the system, such as `Linux-x86_64`, and each system needs its SHA-256.

```toml
[pack]
name = "libs-1"
url = "https://example.com/libs-1-${host}.tar.gz"
sha256 = { "Darwin-arm64" = "…", "Linux-x86_64" = "…", "Windows-AMD64" = "…" }
```

**Making a download.** `[package]` says what `pluss package` puts in the zip: the targets (programs go to `bin/`, libraries to `lib/`), the include folders their users get, other files by folder, and `share/pluss/sdk.txt`, which tells `pluss` on the user's machine how to build against the download. The libraries of the pack that the targets link are copied in with them.

```toml
[package]
name = "shop"
version = "1.2.0"
targets = ["app", "core"]
include = ["include"]
rename = { app = "shop" }

[package.files]
"include" = ["include/**/*.h"]
"licenses" = ["LICENSE"]
```

**Shared libraries on Windows** export only what is marked `__declspec(dllexport)`, as with any DLL.

**Source from elsewhere.** A dependency may be another project in a folder, a commit or an archive, which `pluss` builds with yours. A commit and a checksum name the source exactly. See [source from elsewhere](../api/cli-dependencies.md).

**Following the machine.** A [feature check](../api/cli-checks.md) turns an option on when the machine has a header or a library. A [platform](../api/cli-platforms.md) builds for another machine.

**Finding mistakes.** A test takes a time limit, can be expected to fail or run by itself, and the `asan`, `tsan` and `ubsan` profiles need no table. See [`pluss test`](../api/cli-test.md).

**A file of your own.** `pluss run file.cpp --project folder` tries a single file against a project's libraries. See [`pluss run`](../api/cli-run.md).

**What is rebuilt.** A source is compiled again when its text, or the text of a header it includes, has changed. Changing the flags, the compiler or the download rebuilds as well. Saving a file without changing it rebuilds nothing.
- **At once.** Sources are compiled together, up to one per core and at most eight; `--jobs N` sets the number. When several programs are named, everything they need is compiled together before the first one runs.

Set `PLUSS_USE_CMAKE=1` to build programs with CMake instead. Setting `PLUSS_CMAKE_ARGS` does the same, since only CMake reads those arguments.

**Windows.** The download is built with ClangCL, so `pluss` compiles with `clang++`: the one on your `PATH`, from LLVM, or the one Visual Studio installs with its "C++ Clang tools for Windows" component. The Visual Studio C++ build tools must be installed either way. Without a `clang++`, `pluss` stops and says how to install one; `winget install LLVM.LLVM` is one way.

## Typing `pluss` from anywhere

The one-line installer on the [download page](https://plussible.org/download) downloads PlussII and does this for
you. With a ZIP you unpacked yourself, `pluss` is a file in its `bin` folder. Set it up once, from that folder:

```bash
./pluss setup
```

On Windows, `.\pluss.exe setup` in PowerShell. Open a new terminal, and `pluss` works from every folder.

`pluss setup` adds one folder of your own, `~/.pluss/bin`, to your `PATH` and puts a pointer to the download there. It
says which file it changed. The line is added once: after unpacking a newer download somewhere else, run `setup` from
that one and only the pointer moves. `pluss setup --remove` takes the pointer and the line away and leaves the download
alone. Use `--no-path` to make the pointer and change your `PATH` yourself.

To keep the pointer somewhere other than `~/.pluss`, name a folder of your own. Its `bin` goes on the `PATH`:

```bash
./pluss setup --dir /opt/tools/pluss
```

## Projects with no build file

A folder laid out as below needs no `plussmap.toml` and no `CMakeLists.txt`. `pluss run`, `pluss build` and
`pluss test` work in it as they are.

| Folder | What `pluss` takes it to be |
| --- | --- |
| `src/` | The program. Each file with a `main()` is a program; the other files are shared by the programs and the tests. |
| `lib/<name>/` | A library called `<name>`. Source files directly in `lib/` form one more library. |
| `include/` | Headers that every part can include. |
| `tests/` | Each file with a `main()` is a test; the other files there are helpers shared by the tests. |

A file that includes a `<pluss/...>` header is enough for PlussII to be used; nothing has to declare it. For
example, a folder `weather` holding `src/main.cpp`, `lib/convert/temperature.cpp`,
`lib/convert/convert/temperature.h` and `tests/temperature_test.cpp`:

```bash
pluss run
```

```text
mean: 57.2 F
```

```bash
pluss test
```

```text
passed  temperature_test
1 of 1 tests passed
```

When the project needs something the layout cannot say, such as a shared library, a generated file or a third-party
library, write the layout out and edit it:

```bash
pluss init
```

```toml
[project]
name = "weather"

[all]
include = ["src", "lib", "lib/convert", "tests"]

[target.convert]
type = "static"
sources = ["lib/convert/**/*.cpp"]
deps = ["pluss"]

[target.weather]
sources = ["src/**/*.cpp"]
deps = ["convert", "pluss"]

[target.temperature_test]
type = "test"
sources = ["tests/temperature_test.cpp"]
deps = ["convert", "pluss"]
```

From then on `plussmap.toml` is what is built, and the folders no longer decide anything: a new library or test gets its own
table. New source files inside a folder that a pattern covers are still picked up.

A folder that has a `CMakeLists.txt` and no `plussmap.toml` is built with CMake, as before. The two files can also sit side
by side: `pluss` reads `plussmap.toml`, and CMake reads `CMakeLists.txt`.

## Projects: plussmap.toml

A project of any size is described by one file, `plussmap.toml`, at its top. It says what the targets are and what each is made of; `pluss` works out the order, builds as much at once as the machine takes, and rebuilds only what a change affects. No CMake is involved, on macOS, Linux and Windows.

The shortest one names the project and what it depends on. The targets then come from the folders:

```toml
[project]
name = "sms_intelligence"
deps = ["pluss"]
```

`src/main.cpp` and the other sources under `src/` make the program, `lib/<name>/` makes a library and each file with a
`main()` under `tests/` makes a test. `deps` under `[project]` is given to every target.

`include/` is on the include path, in this form and when you write the targets yourself. Folders below it need no entry:
a header at `include/text/clean/words.h` is included as `#include <text/clean/words.h>`.

The [project file page](../api/cli-project-file.md) has a complete example of this form. Write `[target.<name>]` tables,
as below, when a project needs more than its folders say.

| Command | What it does |
|---|---|
| `pluss run [--target name] [-- arguments]` | builds a program and what it needs, then runs it; `--target` is needed when there are several |
| `pluss build [target ...]` | builds every target that is not a test, or the ones named |
| `pluss test [name ...]` | builds the targets of type `test` (those whose name contains one of the words) and runs them, several at once; one the system kills for lack of memory runs again on its own |
| `pluss package [--out folder] [--suffix name]` | builds what `[package]` names, in the release profile, and zips it with its headers and files, into `dist/` unless told otherwise |

The commands find `plussmap.toml` in the current folder or any folder above it. After `build` and `test`, a bare word is a target or test name; write a folder as a path, such as `./tools`. `--release`, `--debug` and `--profile name` choose the build; `--with name` and `--without name` turn the project's options on and off; `--jobs N`, `--build-dir path`, `--clean`, `--verbose` and `-k` (carry on after a failure) do what they say.

```toml
[project]
name = "shop"
standard = 20

[all]                                  # added to every target
define = ["SHOP=1"]

[target.core]
type = "static"                        # executable (default), static, shared or test
sources = ["src/core/**/*.cpp"]        # * stays in one folder, ** crosses folders
exclude = ["src/core/experimental/*"]
public-include = ["include"]           # public-: also given to whatever depends on core

[target.app]
sources = ["src/app.cpp"]
deps = ["core", "pluss", "compression"]  # targets, dependencies, and "pluss" for PlussII (unless a target of yours has that name)
args = ["--data", "data"]
cwd = "."

[target.core_tests]
type = "test"
sources = ["tests/*.cpp"]
deps = ["core"]

[dependency.compression]               # something not built here
link = ["-lz"]

[dependency.tls]
pkg-config = "openssl"
version = ">=3"

[generate.version]                     # a file filled in from a template
template = "version.h.in"
output = "shop/version.h"
values = { VERSION = "1.2" }

[generate.table]                       # a file a program makes; a list of words, never a shell line
command = ["python3", "tools/table.py", "${gen}/shop/table.h"]
inputs = ["tools/table.py"]
outputs = ["shop/table.h"]

[profile.checked]
flags = ["-O1", "-g", "-fsanitize=address"]
link = ["-fsanitize=address"]
```

**Keys of a target.** `type`, `sources`, `exclude`, `deps`, `include`, `define`, `flags`, `link`, their `public-` forms, `objcxx-flags` (for `.mm` files), `standard`, `pch` (a header to precompile; targets that use `pluss` precompile it unless this is `"none"`), `args` (what `pluss run` and `pluss test` give the program; words after `--` follow them), `cwd`, `needs` (generators to run first) and `default` (`false` leaves the target out of a bare `pluss build`, `run` or `test`; name it to build it). A table such as `[target.core.macos]`, `[target.core.linux]` or `[target.core.windows]` adds to the target on that system only.

**Words that stand for something.** `${project}`, `${build}`, `${gen}` (where generated files go; it is on every target's include path), `${env:NAME}` (`${env:NAME:-text}` gives `text` when the variable is not set), `${pack}` (the folder of the project's third-party libraries, below), and `${target:name}` (the built file of a target, so a generator can run a program the project builds).

**One program for every file.** A `[programs.<group>]` table makes a target from each file that matches, so adding an example or a test is adding a file. It takes the keys of a target, with `each` in place of `sources`, and `name`, where `{file}` stands for the file's name without its ending, `{folder}` for the folder it lies in, and `{path}` for its whole path below the project with `_` in place of each `/`, which no two files share. A pattern may use `**` to reach every folder below, so one group covers the examples of a library, now and later. A pattern that matches no file yet adds nothing: `pluss` notes it each time, which also shows a mistyped one. Its `type` is `executable` or `test`.

```toml
[programs.examples]
each = ["examples/*.cpp"]
exclude = ["examples/draft_*"]
name = "example_{file}"
deps = ["core"]
default = false                        # built when named: pluss run --target example_orders

[programs.checks]
type = "test"
each = ["tests/*_test.cpp"]
deps = ["core"]
```

**Options.** An option is a part of the build that can be left out. `default` lists the systems where it is on; `[x.<option>]` adds to `[x]` when it is on, and `[x.no-<option>]` when it is off.

```toml
[option.gpu]
default = ["macos"]                    # pluss build --without gpu turns it off

[target.core.gpu]
sources = ["src/gpu/*.mm"]

[target.core.no-gpu]
sources = ["src/gpu/none.cpp"]
```

**Third-party libraries as a download.** A `[pack]` table names an archive of ready-made libraries for each system. `pluss` downloads it once, checks it, and `${pack}` stands for where it was unpacked; `PLUSS_DEPS` names a folder to use in its place. `${host}` in the address is the system, such as `Linux-x86_64`, and each system needs its SHA-256.

```toml
[pack]
name = "libs-1"
url = "https://example.com/libs-1-${host}.tar.gz"
sha256 = { "Darwin-arm64" = "…", "Linux-x86_64" = "…", "Windows-AMD64" = "…" }
```

**Making a download.** `[package]` says what `pluss package` puts in the zip: the targets (programs go to `bin/`, libraries to `lib/`), the include folders their users get, other files by folder, and `share/pluss/sdk.txt`, which tells `pluss` on the user's machine how to build against the download. The libraries of the pack that the targets link are copied in with them.

```toml
[package]
name = "shop"
version = "1.2.0"
targets = ["app", "core"]
include = ["include"]
rename = { app = "shop" }

[package.files]
"include" = ["include/**/*.h"]
"licenses" = ["LICENSE"]
```

**Shared libraries on Windows** export only what is marked `__declspec(dllexport)`, as with any DLL.

**Source from elsewhere.** A dependency may be source that `pluss` builds with the project: another project in a folder, a commit, or an archive. Name it in `deps` like any library.

```toml
[dependency.shapes]                    # another project, read from its own plussmap.toml
path = "../shapes"                     # deps = ["shapes"] takes its libraries, ["shapes.core"] one of them

[dependency.words]                     # a commit
git = "https://example.com/words.git"
rev = "0123456789abcdef0123456789abcdef01234567"

[dependency.pack]                      # a .tar.* or .zip, with the sources to compile
url = "https://example.com/pack-1.0.tar.gz"
sha256 = "…"
sources = ["src/*.c"]
include = ["include"]
```

A `git` dependency names the whole 40-character commit and a `url` dependency the file's SHA-256, so a later build takes the same source. Without `sources`, a fetched folder with its own `plussmap.toml` is used as a project, and one without gives its headers (`include/`, or the folder itself). Only the other project's libraries are used, and one with a generated file is not supported.

**Feature checks.** A `[check.<name>]` is tried by compiling: `header` (one or a list) or `code`, with `link`, `include` and `flags` when they are needed. When it succeeds, `<name>` is on as an option, so `[x.<name>]` and `[x.no-<name>]` apply; `--with` and `--without` still decide by hand.

```toml
[check.zstd]
header = "zstd.h"
link = ["-lzstd"]

[target.app.zstd]
define = ["HAVE_ZSTD=1"]
link = ["-lzstd"]
```

**Test limits.** `timeout = 60` stops a program after that many seconds, and `pluss test --timeout 300` limits the targets that name none. `expect-fail = true` makes a test pass by failing; running out of time still fails it. `serial = true` runs a test by itself, after the others, and `pluss test --test-jobs N` limits how many run together without slowing the build (`--jobs` covers both).

**Sanitizers.** `--profile asan`, `tsan` and `ubsan` build with that checker. A `[profile.<name>]` of the project's own comes first.

**Another machine.** A `[platform.<name>]` names what builds for it, chosen with `--platform <name>`.

```toml
[platform.board]
system = "linux"                       # which [x.<system>] tables apply
compiler = "aarch64-linux-gnu-g++"
c-compiler = "aarch64-linux-gnu-gcc"
sysroot = "/opt/board/sysroot"
runner = ["qemu-aarch64"]              # what runs a built program here
```

`target` gives clang the machine's name. A target that depends on `pluss` cannot be built this way, since the download is for the machine you are on.

**A file of your own.** `pluss run try.cpp --project ../shop` builds a single file against that project's libraries, from any folder, without adding it to the project file. It links the library called `pluss` when there is one, and otherwise all the libraries; `--target` names one instead.

**A newer `pluss`.** `requires = "0.0.7"` under `[project]` makes an older `pluss` say so rather than stop at a key it does not know.

**What is rebuilt.** A file is compiled again when it, a header it includes, or the way it is compiled changed. A generator runs again when one of its inputs or its command changed, and what depends on its output is rebuilt only if the output actually differs. Libraries and programs are linked again only when something in them changed. Nothing is written beside your sources: objects, libraries (`lib/`), programs (`bin/`), generated files and a `compile_commands.json` for editors are in the build folder.

**Mistakes are named.** A misspelled key, a dependency that does not exist, targets that need one another in a circle, a pattern of a target that matches nothing (a program group's pattern is only noted) or an unset environment variable is reported with the file's line before anything is built.

## Practical Examples

These examples were run with a macOS development distribution. Paths, compiler versions, and the release channel vary by installation. Output excerpts retain the lines needed to understand the result.

### Example 1

Run `doctor` after extracting the download. It checks the package, compiler, link step, and an executable built against the selected distribution. A failed step reports what to fix; this run completed every step.

```text
$ pluss doctor
```

**Output excerpt**

```text
pluss 0.0.6 (development)
  [ok]   C++ compiler: Apple clang version 21.0.0 (clang-2100.4.1.1)
  [ok]   a test program compiled and linked against this download
  [ok]   the test program ran
sum:       6
Everything needed to run programs is in place.
```

The full result also names the download's path, the compiler the libraries were built with, the operating system and the compute platforms.

### Example 2

Save this as `hello.cpp`. `pluss run` builds it against the selected download, executes it in the current directory, and passes arguments after `--` to the program. The Series sum gives a small check that the code reached the Pluss library.

```cpp
#include <pluss/pluss.h>
#include <iostream>

int main(int argc, char** argv) {
  auto values = pluss::make_series({1.0, 2.0, 3.0});
  std::cout << "sum: " << values.sum().item<double>() << '\n';
  std::cout << "arguments:";
  for (int i = 1; i < argc; ++i) std::cout << ' ' << argv[i];
  std::cout << '\n';
}
```

```text
$ pluss run hello.cpp
$ pluss run hello.cpp -- --flag x
```

**Output from the two runs**

```text
sum: 6
arguments:
sum: 6
arguments: --flag x
```

The second run reuses the cached build because the source did not change. The first run of a new download can take longer while the shared precompiled header is built.

### Example 3

Local implementation files can be discovered from a program's headers. In this small project `app1.cpp` includes `stats.h`, so `stats.cpp` is built with it. `app2.cpp` is a second independent program.

```text
myproject/
  app1.cpp
  app2.cpp
  stats.h
  stats.cpp
```

`stats.h`:

```cpp
int spread();
```

`stats.cpp`:

```cpp
#include "stats.h"
int spread() { return 8; }
```

`app1.cpp`:

```cpp
#include "stats.h"
#include <iostream>
int main() { std::cout << "spread: " << spread() << '\n'; }
```

`app2.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "second: " << 12 << '\n'; }
```

```text
$ pluss run app1.cpp app2.cpp
```

**Output**

```text
pluss: running app1.cpp
spread: 8
pluss: running app2.cpp
second: 12
```

Use `--parallel` when the programs can run independently. Their outputs remain grouped in source-file order even if execution overlaps.

```text
$ pluss run app1.cpp app2.cpp --parallel
```

**Output**

```text
== app1.cpp (exit code 0)
spread: 8
== app2.cpp (exit code 0)
second: 12
```

Only name files with `main()` on the command line. `stats.cpp` is an implementation dependency, not a program to run.

### Example 4

`check` compiles and links without starting the executable. With `--json`, it returns structured diagnostics for an editor or AI coding assistant. Save this intentionally invalid program as `bad.cpp`:

```cpp
#include <pluss/pluss.h>
int main() {
  auto s = pluss::make_series({1.0, 2.0});
  auto t = s.no_such_method();
  return undefined_name;
}
```

```text
$ pluss check bad.cpp --json
```

**Diagnostic messages from the JSON output**

```text
line 4, column 14: no member named 'no_such_method' in 'pluss::codem::Series'
line 5, column 10: use of undeclared identifier 'undefined_name'
```

The JSON contains the source file path, `ok: false`, `stage: "build"`, and each diagnostic's line, column, severity, and message. After correcting the code, a successful check reports that it compiled and linked:

```text
$ pluss check good.cpp
ok: good.cpp compiles and links against PlussII 0.0.6
```

### Example 5

`--report` runs a program and saves its printed output and visual results in an HTML page. Here `show()` places a table and chart into that report. Save the program as `summary.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/datastore.h>
#include <iostream>

int main() {
  auto frame = pluss::loader::datastore("sales").frame();
  std::cout << "rows: " << frame.ncases() << '\n';
  frame.head().show();
  frame.plot().line("month", "revenue").show();
}
```

```text
$ pluss run --report summary.cpp
```

**Output**

```text
rows: 24
pluss: wrote the report to /home/you/research/summary-report.html (2 tables and plots, exit code 0)
```

The report path follows the current directory; this example was run in a temporary one. To choose the report name, use `pluss run --report=analysis.html summary.cpp`. A named report applies to one program; with several programs use bare `--report` so each gets a separate page.

### Example 6

`pluss new` creates a project that `pluss` builds on its own:

```text
$ pluss new research_app
$ cd research_app
$ pluss run
```

The folder also holds a `CMakeLists.txt`, with a preset that names the download that created it. To build with CMake instead:

```text
$ cmake --preset default
$ cmake --build --preset default
$ ./build/research_app
```

**Output excerpts**

```text
-- Configuring done
-- Generating done
[100%] Built target research_app
0    | Accra     2024-01  116    27.84    3
[6 cs x 5 feat]
[8 cs x 3 feat]
```

The generated `main.cpp` reads the built-in sales data and prints its first rows and summary statistics. Once the project grows, add sources and targets to its `plussmap.toml` (see Projects: plussmap.toml above), or to its `CMakeLists.txt` if you build with CMake.

### Example 7

Build options belong to `pluss`; values after `--` belong to the executable. A release build has its own cache, separate from the default and debug builds.

```text
$ pluss run --release hello.cpp -- --input sample.csv
```

**Output**

```text
sum: 6
arguments: --input sample.csv
```

Use `--debug` for a debug build, `--verbose` for the compiler output, and `--clean` to discard the selected build cache when diagnosing a stale build. Ordinary source edits are detected without `--clean`.

### Example 8

Check several independent programs before a long run. Each named file must have its own `main()`; a nonzero command exit means at least one check failed.

```text
$ pluss check app1.cpp app2.cpp
```

**Output**

```text
ok: app1.cpp compiles and links against PlussII 0.0.6
ok: app2.cpp compiles and links against PlussII 0.0.6
```

For machine-readable results use `--json`. To check code from standard input rather than a named file, pass `-` as the source argument.

### Example 9

`version` identifies the download and channel selected by this executable. `help` lists its commands and build options. These two checks do not create a build.

```text
$ pluss version
$ pluss help
```

**Output excerpt**

```text
0.0.6 development
pluss 0.0.6 (development)

  pluss run [--target name] [-- args]               build and run a program of the project here: plussmap.toml, or
                                                     with no file at all, src/ lib/ include/ tests/
  pluss build [target ...]                          build the project's targets
```

The [help page](../api/cli-help.md) shows the whole list.

Use `pluss kernel check` to diagnose notebook and VS Code integration before installing a kernel. It can report missing Python packages or an outdated editor extension independently of the C++ build. The [notebook guide](tils-notebook.md) covers installation, naming, checking, and removal in detail.

### Example 10

This project has a reusable library and two programs. Save the files under one folder. Each executable links `calc`, which links PlussII; `pluss run` builds that dependency before starting the selected program. The build rules state the target boundaries explicitly, so there is no need to guess which `.cpp` files belong together.

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.28)
project(example LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
find_package(Pluss REQUIRED)
add_library(calc STATIC calc.cpp)
target_link_libraries(calc PUBLIC Pluss::PlussII)
add_executable(alpha alpha.cpp)
target_link_libraries(alpha PRIVATE calc)
add_executable(beta beta.cpp)
target_link_libraries(beta PRIVATE calc)
```

`calc.cpp`:

```cpp
#include <pluss/pluss.h>
double total() {
  return pluss::make_series({1.0, 2.0, 3.0}).sum().item<double>();
}
```

`alpha.cpp`:

```cpp
#include <iostream>
double total();
int main(int argc, char**) {
  std::cout << "alpha " << total() << " " << argc << '\n';
}
```

`beta.cpp`:

```cpp
#include <iostream>
double total();
int main() { std::cout << "beta " << total() << '\n'; }
```

Run from the project folder, selecting `alpha` because the project has two executables:

```text
$ pluss run . --target alpha -- one two
```

**Output**

```text
pluss: configuring /path/to/example
pluss: building alpha
pluss: running alpha
alpha 6 3
```

Use `pluss build . --target calc` to compile the library without running a program. On a machine with more than one executable, `pluss run .` lists the available targets and asks you to choose one.

## Pitfalls

- **Keep `pluss` inside the download's `bin` folder.** It finds the headers and libraries from where it sits. Put that folder on your `PATH`, or run [`pluss setup`](../api/cli-setup.md), instead of copying the file somewhere else.
- **Name programs, not implementation files.** Each source named on `run` has its own `main()`; a local `.cpp` implementing an included header is built with its program.
- **Let `doctor` say what is missing.** When nothing builds, [`pluss doctor`](../api/cli-doctor.md) tries each step and names the one that fails.

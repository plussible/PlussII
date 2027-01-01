# 8. Libraries installed on the machine

A library that is already installed (by your system's package manager, by an installer, or by building it yourself) is
named in `plussmap.toml` by the folder it is installed in. `pluss` reads what that folder says about the library and
builds with it. You do not write include paths, link lines or defines.

## How it works

Write one table and give it a `prefix`:

```toml
[dependency.widget]
prefix = "/opt/widget"
```

Then put the name in the `deps` of whatever uses it. `prefix` is the folder that holds the library's `include/` and `lib/`.
`pluss` looks in it in this order and stops at the first that answers:

| Step | What `pluss` reads | What it takes from it |
| --- | --- | --- |
| 1 | a rule it has for the library's name (`torch`, `pybind11`; see [Names with a rule of their own](#names-with-a-rule-of-their-own)) | what that library needs that its files do not say |
| 2 | the CMake package files the library installed, under `lib/cmake/` (or `lib64/cmake/`, `lib/<system>/cmake/`, `share/cmake/`, `share/<name>/`) | the include folders, the defines and the libraries of its targets, and of the targets they need |
| 3 | the library's pkg-config file, `lib/pkgconfig/<name>.pc` (and the files it names under `Requires`) | `Cflags` and `Libs` |
| 4 | the folder itself | `include/`, and a library in `lib/` that carries the name |

Everything is read as text. CMake is not run and pkg-config is not started, and neither has to be installed. What was
found is used for every program and library that lists the dependency, and it reaches whatever uses those in turn.

Three more keys go with a `prefix`:

| Key | What it does |
| --- | --- |
| `components` | the compiled parts of a library that comes in several, such as `["filesystem", "system"]`. Each part brings the parts it needs. |
| `version` | `">=2.0"`, `"<3"`, `"=2.5.1"`: stops the build when the files in the folder say another version is installed |
| `optional` | `true`: a missing or empty folder switches the library off instead of stopping the build (`PLUSS_HAVE_<NAME>` is then `0`) |

`prefix` can be a path from the project's own folder, an absolute path, `${env:NAME}` (the folder comes from an
environment variable) or `${env:NAME:-/fallback}` (the fallback is used when the variable is not set). `libs` is still
there for a library whose files you want to name yourself; with `libs`, nothing is discovered.

Whatever you write beside `prefix` (`include`, `define`, `flags`, `link`) is added to what was found, so a library can be
mostly discovered and adjusted by hand.

## Three libraries, three layouts

`vendor/` holds three libraries, installed in the three ways libraries come. `records` shipped CMake package files,
`pcfile` shipped a pkg-config file, and `plain` shipped headers and nothing else.

<!-- file: c8_installed/vendor/records/lib/cmake/records/records-targets.cmake -->
`vendor/records/lib/cmake/records/records-targets.cmake`:

```text
add_library(records::records INTERFACE IMPORTED)

set_target_properties(records::records PROPERTIES
  INTERFACE_COMPILE_DEFINITIONS "RECORDS_LEVEL=3;$<$<CONFIG:Debug>:RECORDS_CHECKS>"
  INTERFACE_INCLUDE_DIRECTORIES "$<BUILD_INTERFACE:/where/it/was/built>;${_IMPORT_PREFIX}/include"
)
```
<!-- /file -->

Only the parts of a CMake package file that describe the library are read: the targets, and what each defines, includes
and links. A `$<BUILD_INTERFACE:...>` item, which names a folder of the machine that built the library, is dropped, and a
`$<$<CONFIG:Debug>:...>` item is dropped because the build is a release build. `${_IMPORT_PREFIX}` is the folder
the library is in.

<!-- file: c8_installed/vendor/pcfile/lib/pkgconfig/pcfile.pc -->
`vendor/pcfile/lib/pkgconfig/pcfile.pc`:

```text
prefix=/where/it/was/installed
includedir=${prefix}/include

Name: pcfile
Description: A small library
Version: 2.5.1
Cflags: -I${includedir} -DPCFILE_MODE=4
Libs:
```
<!-- /file -->

A pkg-config file written for the machine that installed it names that machine's folder in `prefix`. When that folder is
not there, `pluss` takes the folder you gave it instead, so a library that was copied or moved still works.

The program uses all three and prints what each one defined:

<!-- file: c8_installed/main.cpp -->
`main.cpp`:

```cpp
#include <iostream>

#include <pcfile/pcfile.h>
#include <plain/plain.h>
#include <records/records.h>

int main() {
  std::cout << "records " << records_level() << "\n";
  std::cout << "pcfile " << pcfile_mode() << "\n";
  std::cout << "plain " << plain_answer() << "\n";
}
```
<!-- /file -->

<!-- file: c8_installed/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "installed"
deps = ["records", "pcfile", "plain"]

# Each library is named by the folder it is installed in, and nothing else.
[dependency.records]
prefix = "vendor/records"

[dependency.pcfile]
prefix = "vendor/pcfile"
version = ">=2.0"

[dependency.plain]
prefix = "vendor/plain"

[target.installed]
sources = ["main.cpp"]
```
<!-- /file -->

<!-- run: c8_installed | pluss run -->
```bash
pluss run --project
```

```text
records 3
pcfile 4
plain 42
```
<!-- /run -->

`records` brought `RECORDS_LEVEL=3` from its package file, `pcfile` brought `PCFILE_MODE=4` from its `Cflags`, and `plain`
needed only its `include/`.

## See what was found

`pluss find` prints what a build will use for a folder, and the files it was read from. Use it to check a library before you
build, or to copy a line into `plussmap.toml` and write it yourself.

<!-- run: c8_installed | pluss find records --prefix vendor/records -->
```bash
pluss find records --prefix vendor/records
```

```text
records: found in the CMake package records of records
  read vendor/records/lib/cmake/records/records-targets.cmake

what a build adds:
include = ["vendor/records/include"]
define = ["RECORDS_LEVEL=3"]
(no library to link: the headers are all there is)
```
<!-- /run -->

The same for the pkg-config file:

<!-- run: c8_installed | pluss find pcfile --prefix vendor/pcfile -->
```bash
pluss find pcfile --prefix vendor/pcfile
```

```text
pcfile 2.5.1: found in the pkg-config file of pcfile
  read vendor/pcfile/lib/pkgconfig/pcfile.pc

what a build adds:
include = ["vendor/pcfile/include"]
define = ["PCFILE_MODE=4"]
(no library to link: the headers are all there is)
```
<!-- /run -->

And for the folder with nothing but headers:

<!-- run: c8_installed | pluss find plain --prefix vendor/plain -->
```bash
pluss find plain --prefix vendor/plain
```

```text
plain: found in the folder's include/ and lib/

what a build adds:
include = ["vendor/plain/include"]
(no library to link: the headers are all there is)
```
<!-- /run -->

The last line of each answer says what the library needs linked. All three here are header-only. A library with compiled
parts adds a `link = [...]` line with the library files and the run-time search path that finds them.

## A version that is not installed

`version = ">=3.0"` against a folder that holds 2.5.1:

<!-- file: c8_version/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "version"
deps = ["pcfile"]

[dependency.pcfile]
prefix = "vendor/pcfile"
version = ">=3.0"

[target.version]
sources = ["main.cpp"]
```
<!-- /file -->

<!-- run: c8_version | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: dependency 'pcfile' needs version >=3.0; the installed one is 2.5.1
```

The command ends with exit code 2.
<!-- /run -->

The version is read from the file that described the library: the `Version:` line of a pkg-config file, or the version file
of a CMake package (or, failing that, the number in the package folder's name). A library whose files do not say which
version it is stops the build too, so a check never passes silently.

## A library that comes in several parts

Some libraries install each part under its own name. Here `wide` installed `wide-8` and `wide-16`. Without a choice, the
build stops and says what it found:

<!-- run: c8_parts | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: dependency 'wide': wide is installed in several parts (wide-16, wide-8); name the ones you use with components, as in components = ["16"]
```

The command ends with exit code 2.
<!-- /run -->

`components` picks the part (or parts) the program uses:

<!-- file: c8_parts_named/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "parts_named"
deps = ["wide"]

[dependency.wide]
prefix = "vendor/wide"
components = ["16"]

[target.parts_named]
sources = ["main.cpp"]
```
<!-- /file -->

<!-- run: c8_parts_named | pluss run -->
```bash
pluss run --project
```

```text
wide 16
```
<!-- /run -->

For a library whose package files name each part, `components = ["filesystem"]` takes the target of that part and the
targets it needs.

## A folder that describes nothing

If none of the four steps finds anything, the build stops and names what it looked for:

<!-- run: c8_missing | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: dependency 'gadget': nothing in './vendor/empty' describes gadget. Looked for
  CMake package records: lib/cmake/gadget*/ with exported targets
  a pkg-config file: lib/pkgconfig/gadget.pc
  include/ and a library named gadget in lib/
Name the library files yourself with 'libs', or point 'prefix' at the folder that holds include/ and lib/
```

The command ends with exit code 2.
<!-- /run -->

Add `include`, `link` and the rest by hand, or give `libs`, or point `prefix` at the folder that holds `include/` and `lib/`.

## One prefix for every library

A project that installs all its libraries in one folder, as a package manager does, writes the folder once under
`[project]`. A name in `deps` that is no target and has no `[dependency.name]` table is then a library installed there, and
`pluss` discovers it as it does for `prefix` alone. A table of its own still wins for a library that lives elsewhere.

<!-- file: c8_shared/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "shared"
prefix = "stock"          # one folder holds every library below

[target.shared]
sources = ["main.cpp"]
deps = ["records", "pcfile", "plain"]
```
<!-- /file -->

<!-- run: c8_shared | pluss run -->
```bash
pluss run --project
```

```text
records 3
pcfile 4
plain 42
```
<!-- /run -->

`${env:NAME}` and `${env:NAME:-fallback}` work in this `prefix` as in any other, so the folder can come from the environment.
A name that is misspelt is not caught by a table that was never written; the build stops with the message that names the
library and the places it looked in.

## Names with a rule of their own

Two names are known to `pluss`, because their files are not enough:

| Name | What `pluss` adds |
| --- | --- |
| `torch` | its two include folders, the defines its libraries were built with, and its libraries from `lib/`. A project that lists both `pluss` and `torch` in `deps` is also built with `PLUSS_ENABLE_TORCH=1`, which turns on PlussII's Torch support. |
| `pybind11` | its headers, plus the headers of the Python that will load the extension. The Python is the one named by `PLUSS_PYTHON`, otherwise `python3` (`python` on Windows). On macOS the link line gets `-Wl,-undefined,dynamic_lookup`, and on Windows Python's import library. |

A Python extension is a library that another program loads by its own name, so it is a `type = "module"` target: the file is
`name.so` (`name.pyd` on Windows), with no `lib` prefix.

```toml
[dependency.pybind11]
prefix = "/opt/pybind11"

[target.fastmath]
type = "module"
sources = ["src/fastmath.cpp"]
deps = ["pybind11"]
```

Run Python with the folder of the build as its path, and `import fastmath` finds the file.

## On Windows

A library built as a DLL has to be found when the program runs: put the folder of its `.dll` files on `PATH`, or build the
library as a static library. `pluss` links the import libraries the package names and does not copy DLLs.

## Decisions

| You have | Write |
| --- | --- |
| a library installed by a system or an installer | `prefix` alone |
| a library in a folder only some machines have | `prefix = "${env:NAME:-/usual/place}"`, and `optional = true` if the program can do without it |
| a library with several compiled parts | `prefix` and `components` |
| a library you must have at least a version of | `prefix` and `version` |
| files you want to name yourself | `prefix` and `libs`, or `include`, `define` and `link` without a `prefix` |
| many libraries installed in one folder | `prefix` under `[project]`, and just the names in `deps` |
| that one folder differs on each machine | leave `prefix` out of the file and set `PLUSS_PREFIX` when you run `pluss` (the file's own `prefix` wins) |
| CUDA, which `pluss` finds by itself (on Linux) | `deps = ["cuda"]` or `deps = ["cudnn"]`: no table at all |
| the library's source | `path`, `git` or `url` ([chapter 6](06_third_party.md)) |

## Pitfalls

- **A prefix one level too high or too low.** `prefix` is the folder that holds `include/`, not the one that holds the
  library's folder, and not `include/` itself. A folder with no `include/` and no records is reported as describing nothing.
- **A header-only answer for a library that has compiled parts.** When `lib/` holds libraries but none carries the dependency's
  name, `pluss` says so on the standard error output and goes on with headers only. Give `libs`, `components` or `link`.
- **A relative `prefix`.** It is read from the project's own folder, not from the folder you ran `pluss` in.
- **A library the CMake files describe but whose files are elsewhere.** The folders and library files are taken from the
  package files, so a package that names a folder that no longer exists fails at the link, with the compiler's own message.
  `pluss find` shows the paths it will use.

## Where next

[Chapter 9](09_many_folders.md) puts a project's folders together, each with its own `plussmap.toml`.

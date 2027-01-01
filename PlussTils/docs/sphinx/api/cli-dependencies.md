# Source from elsewhere

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

A `[dependency.name]` may be source that `pluss` builds together with your project: another project in a folder, a
commit, or an archive. Name it in `deps` like any library. Use it instead of copying another project's files into yours.

## Keys

| Key | Meaning | When to use it |
|---|---|---|
| `path` | a folder, from the project's own folder | code you keep beside this project |
| `git`, `rev` | an `https://` address and the whole 40-character commit | code under version control elsewhere |
| `url`, `sha256` | the address of a `.tar.*` or `.zip` and its 64-character checksum | a released archive |
| `sources` | patterns, inside that folder, of the files to compile | the folder has no `plussmap.toml` of its own, or you want only some files |
| `include`, `define`, `flags`, `link` | what the compiler is given; paths are inside that folder | headers that are not in `include/` |
| `framework` | macOS frameworks to link, as in `framework = ["Accelerate"]` (each becomes `-framework Accelerate` on the link line of every target that uses the dependency; put it in a `[dependency.name.macos]` table to keep it off other systems) | a library macOS ships as a framework |
| `prefix`, `libs` | a folder where a library is installed, and the names of its libraries to link (leave `libs` out and `pluss` reads them from the folder) | a library that is already on the machine (see [Installed libraries](#installed-libraries)) |
| `components` | the compiled parts of a large library found in a `prefix`, such as `["filesystem"]` | a library that installs its parts under their own names |
| `optional` | `true`: a missing `prefix` switches the library off instead of stopping the build | a library the program can do without |

A dependency takes one of `path`, `git` or `url`. A commit and a checksum name the source exactly, so a later build
takes the same files. A download is made once and kept.

What `deps = ["name"]` gives you depends on the folder:

| The folder | What you get |
|---|---|
| has its own `plussmap.toml`, and you give no `sources` | that project's libraries; `"name.library"` takes one of them |
| you give `sources` | one library made of those files |
| neither | its headers: `include/`, or the folder itself |

Only the other project's libraries are used, never its programs or tests, and a library with a generated file is not
supported. The code is compiled like your own, so name only sources you trust.

## Examples

### Example 1: another project in a folder

`shapes` is a project of its own, and `floor` uses its library.

`../shapes/plussmap.toml`:

```toml
[project]
name = "shapes"

[target.core]
type = "static"
sources = ["src/*.cpp"]
```

`../shapes/include/shapes/area.h`:

```cpp
#pragma once
int area(int side);
```

`../shapes/src/area.cpp`:

```cpp
#include <shapes/area.h>

int area(int side) { return side * side; }
```

`plussmap.toml`:

```toml
[project]
name = "floor"

[dependency.shapes]
path = "../shapes"

[target.floor]
sources = ["main.cpp"]
deps = ["shapes"]
```

`main.cpp`:

```cpp
#include <iostream>
#include <shapes/area.h>

int main() { std::cout << "floor: " << area(4) << " tiles" << std::endl; }
```

```bash
pluss run --project
```

```text
floor: 16 tiles
```

### Example 2: headers only

`units` has no `plussmap.toml` and there are no `sources`, so its `include/` folder is all that is used.

`../units/include/units.h`:

```cpp
#pragma once

inline double metres(double feet) { return feet * 0.3048; }
```

`plussmap.toml`:

```toml
[project]
name = "ruler"

[dependency.units]
path = "../units"

[target.ruler]
sources = ["main.cpp"]
deps = ["units"]
```

`main.cpp`:

```cpp
#include <iostream>
#include <units.h>

int main() { std::cout << "10 feet is " << metres(10) << " m" << std::endl; }
```

```bash
pluss run --project
```

```text
10 feet is 3.048 m
```

### Example 3: a commit

`sources` and `include` pick the files used from the commit.

`plussmap.toml`:

```toml
[project]
name = "commit"

[dependency.greeting]
git = "https://github.com/plussible/PlussII.git"
rev = "8a6201b670c1c8b1adae98e9a1e72a47b26b11fe"
sources = ["PlussTils/examples/tils/cli/greeting/src/*.cpp"]
include = ["PlussTils/examples/tils/cli/greeting/include"]

[target.commit]
sources = ["main.cpp"]
deps = ["greeting"]
```

`main.cpp`:

```cpp
#include <greeting.h>
#include <iostream>

int main() { std::cout << greeting() << std::endl; }
```

```bash
pluss run --project
```

```text
akwaaba
```

### Example 4: an archive

An archive that holds a single folder means that folder.

`plussmap.toml`:

```toml
[project]
name = "archive"

[dependency.greeting]
url = "https://raw.githubusercontent.com/plussible/PlussII/8a6201b670c1c8b1adae98e9a1e72a47b26b11fe/PlussTils/examples/tils/cli/greeting-1.0.tar.gz"
sha256 = "8600b6546cbc6ee26eb393057feb1b8cfa862fb5dd1b6f8b2a5a3c89e3da6f82"
sources = ["src/*.cpp"]
include = ["include"]

[target.archive]
sources = ["main.cpp"]
deps = ["greeting"]
```

`main.cpp`:

```cpp
#include <greeting.h>
#include <iostream>

int main() { std::cout << greeting() << std::endl; }
```

```bash
pluss run --project
```

```text
akwaaba
```

### Example 5: a download that is not the one named

A file with another checksum is refused and nothing from it is used.

`plussmap.toml`:

```toml
[project]
name = "wrongsum"

[dependency.greeting]
url = "https://raw.githubusercontent.com/plussible/PlussII/8a6201b670c1c8b1adae98e9a1e72a47b26b11fe/PlussTils/examples/tils/cli/greeting-1.0.tar.gz"
sha256 = "0000000000000000000000000000000000000000000000000000000000000000"
sources = ["src/*.cpp"]

[target.wrongsum]
sources = ["main.cpp"]
deps = ["greeting"]
```

```bash
pluss build --project
```

```text
pluss: downloading greeting from https://raw.githubusercontent.com/plussible/PlussII/8a6201b670c1c8b1adae98e9a1e72a47b26b11fe/PlussTils/examples/tils/cli/greeting-1.0.tar.gz
pluss: could not unpack https://raw.githubusercontent.com/plussible/PlussII/8a6201b670c1c8b1adae98e9a1e72a47b26b11fe/PlussTils/examples/tils/cli/greeting-1.0.tar.gz
the download does not match its checksum
```

The command ends with exit code 2.

### Example 6: a commit given in short

`plussmap.toml`:

```toml
[project]
name = "shortrev"

[dependency.greeting]
git = "https://github.com/plussible/PlussII.git"
rev = "8a6201b67"

[target.shortrev]
sources = ["main.cpp"]
deps = ["greeting"]
```

```bash
pluss build --project
```

```text
pluss: plussmap.toml:4: [dependency.greeting]: 'git' is an https:// address and 'rev' the whole 40-character commit
```

The command ends with exit code 2.

## Installed libraries

A library that is already on the machine needs no source. Give the folder where it is installed as `prefix`, and the names
of the libraries to link as `libs`. `pluss` adds the folder's `include/` to the include path, its `lib/` (and `lib64/`) to the
link and run-time search paths, and links each name in `libs` the way the system expects (`-lname`, or `name.lib` on
Windows). A relative `prefix` is read from the project's own folder, and `${env:NAME}` takes the folder from an environment
variable, so no machine's path is written in the file.

Every dependency with a `prefix` defines `PLUSS_HAVE_<NAME>` (the name in capitals, other characters as `_`) as `1` when its
folder was found and `0` when an `optional` one was missing. A missing folder that is not `optional` stops the build and
names the library.

### A prefix alone

Write only the folder, and `pluss` works out the rest from what the library installed. It reads, in this order, and stops at the
first that answers:

1. a rule for Torch, whose own files are scripts, not records: its include folders, the defines it was built with, and the
   libraries in its `lib/`;
2. the CMake package records under `lib/cmake` (read as text; CMake is not run and need not be installed): the library's
   targets, with what each defines, includes and links, and the targets those need;
3. the pkg-config file under `lib/pkgconfig` (read as text), with the files it requires;
4. the folder's own `include/`, and the libraries in `lib/` that carry the name.

```toml
[project]
deps = ["pluss", "torch", "widget"]

[dependency.torch]
prefix = "${env:TORCH_HOME}"

[dependency.widget]
prefix = "/opt/widget"
```

`components` names the compiled parts of a library that is made of several, as in `components = ["filesystem", "system"]`.
`version = ">=1.80"` stops the build when the files in the folder say an older one is installed. Anything written beside
`prefix` (`include`, `define`, `flags`, `link`) is added to what was found, so a library can be mostly discovered and
adjusted by hand. A project that lists both `pluss` and `torch` in `deps` is compiled with `PLUSS_ENABLE_TORCH=1`.

[`pluss find`](cli-find.md) prints what `pluss` works out for a folder, and the files it read, so the answer can be copied into
`plussmap.toml` and written by hand. `pybind11` is found the same way, and its headers need Python's: `pluss` asks the Python named by `PLUSS_PYTHON` (else `python3`) where its headers are, and adds the switch a Python extension needs to leave Python's own symbols to the interpreter. Build the extension as a `type = "module"` target (see [Building a Python extension](cli-project-file.md#building-a-python-extension)).

A library installed in several parts under one name (`wide-8` and `wide-16`) stops the build with the list, and `components = ["8"]` picks the ones used. Where nothing in the folder describes the library, the build stops, names the places that
were looked in, and says to give `libs`.

### Example 7: a folder of headers, found by its prefix

`vendor/include/shapes/shapes.h` is a header that defines `square_area`. `vendor` is the prefix, and a header-only library
has no `libs`.

`plussmap.toml`:

```toml
[project]
name = "shapes_demo"

[dependency.shapes]
prefix = "vendor"

[target.shapes_demo]
sources = ["main.cpp"]
deps = ["shapes"]
```

`main.cpp`:

```cpp
#include <iostream>
#include <shapes/shapes.h>

int main() {
  std::cout << "square of 3: " << square_area(3.0) << "\n";
  std::cout << "have shapes: " << PLUSS_HAVE_SHAPES << "\n";
}
```

```bash
pluss run --project
```

```text
square of 3: 9
have shapes: 1
```

### Example 8: a library the program can do without

`vendor/turbo` does not exist on this machine. The dependency is `optional`, so the build goes on and `PLUSS_HAVE_TURBO` is `0`.

`plussmap.toml`:

```toml
[project]
name = "optionaldemo"

[dependency.turbo]
prefix = "vendor/turbo"
libs = ["turbo"]
optional = true

[target.optionaldemo]
sources = ["main.cpp"]
deps = ["turbo"]
```

`main.cpp`:

```cpp
#include <iostream>

int main() {
#if PLUSS_HAVE_TURBO
  std::cout << "turbo is on" << std::endl;
#else
  std::cout << "turbo is off, using the plain path" << std::endl;
#endif
}
```

```bash
pluss run --project
```

```text
turbo is off, using the plain path
```

### Example 9: the folder comes from an environment variable that is not set

`prefix = "${env:SHAPES_HOME}"` keeps the machine's path out of the file. Without the variable the build stops and names it.

`plussmap.toml`:

```toml
[project]
name = "shapes_demo"

[dependency.shapes]
prefix = "${env:SHAPES_HOME}"

[target.shapes_demo]
sources = ["main.cpp"]
deps = ["shapes"]
```

```bash
pluss build --project
```

```text
pluss: the project file uses ${env:SHAPES_HOME}, and the environment variable SHAPES_HOME is not set
```

The command ends with exit code 2.

## See also

[`plussmap.toml`](cli-project-file.md) · [`pluss build`](cli-build.md) · [Feature checks](cli-checks.md)

# pluss build

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss build` compiles and links a project without running it: every library and program, or only the targets you name,
with whatever they depend on. The project is a [`plussmap.toml`](cli-project-file.md), or a folder laid out as `src/`,
`lib/`, `include/` and `tests/`.

## Usage

```text
pluss build program.cpp [more.cpp ...] [options]
pluss build --target name ... [options]
pluss build --project [options]
```

There are three ways to say what to build, and naming nothing is an error.

- **Files.** `pluss build a.cpp b.cpp` (or just `a b`) builds each file as a program of its own, with nothing from any project, and does not run it. Each file needs its own `main`. The path of each program is printed.
- **`--target`.** From a project's folder, `--target name ...` builds those targets, each named by its target or by its file (`a.cpp`), together with everything they depend on, as `plussmap.toml` says.
- **`--project`.** From a project's folder, builds every library and program. Tests are built by [`pluss test`](cli-test.md), and a target marked `default = false` only when you name it with `--target`.

A file does not mix with `--target` or `--project`, and `--target` and `--project` do not mix either.

| Option | Meaning |
|---|---|
| `--target name ...` | build these targets, each by its name or by the file of its program, with what they depend on |
| `--project` | build the whole project: every library and program not marked `default = false` |
| `--release` | optimise fully, with no debug information |
| `--debug` | no optimisation, with debug information |
| `--profile name` | `relwithdebinfo` (the default: optimised, keeping readable stack traces), `release`, `debug`, `asan`, `tsan`, `ubsan`, or a `[profile.name]` of `plussmap.toml`. `--release` and `--debug` are short for the first two |
| `--with name`, `--without name` | turn an `[option.name]` of `plussmap.toml` on or off |
| `--platform name` | build for a [`[platform.name]`](cli-platforms.md) of `plussmap.toml` |
| `--jobs N` | how many files to compile at once, 1 to 999 (the default is the number of cores, limited by memory) |
| `--compiler path` | the C++ compiler to build with: a name on the path, or the path to it. The same as `CXX` for this command; it wins over `CXX` and over `compiler` in `plussmap.toml` |
| `--build-dir path` | put the results in this folder instead of the cache |
| `--clean` | discard what was built and start again; only folders `pluss` built into are deleted |
| `--verbose` | show every command as it runs |
| `-k`, `--keep-going` | carry on past a failed step and report every failure |
| `--unlisted` | build nothing; list the source files in an `examples`, `test` or `tests` folder that no target builds, and exit 1 if there are any |

A folder that has only a `CMakeLists.txt` is built with CMake, and then only `--target`, `--build-dir`, `--jobs` (1 to 256),
`--release`, `--debug`, `--clean` and `--verbose` are used.

## For your editor

Every build of a project writes `compile_commands.json` beside `plussmap.toml`: for each source file of the project, the
compiler and the words it was given, with the include folders and defines the build uses. It is the file editors and language
servers look for by that name, so an editor that reads it underlines and completes what the build compiles, with nothing to
set. In VS Code's C/C++ extension, set `compileCommands` in `.vscode/c_cpp_properties.json` to
`${workspaceFolder}/compile_commands.json`; [`pluss new`](cli-new.md) writes that file. The list is rewritten only when it
changes, and a `compile_commands.json` that another tool wrote is left as it is. The same list is also kept in the build
folder. Leave `compile_commands.json` out of version control: it holds this machine's paths.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | everything asked for was built |
| `1` | a step failed |
| `2` | the command line or `plussmap.toml` is wrong |

Three profiles need no `[profile.name]` table: `asan` checks memory use, `tsan` checks threads and `ubsan` stops on
undefined behaviour. A project's own profile of the same name comes first. [`pluss test`](cli-test.md) shows one at
work.

Without `--build-dir` the results go to a cache folder, and nothing is written beside your sources. Tests are built by
[`pluss test`](cli-test.md), and targets marked `default = false` only when named.

## Examples

### Example 1: a folder with no build file

`lib/geometry/geometry/area.h`:

```cpp
#pragma once
double circle_area(double radius);
```

`lib/geometry/area.cpp`:

```cpp
#include <geometry/area.h>
double circle_area(double radius) { return 3.141592653589793 * radius * radius; }
```

`src/main.cpp`:

```cpp
#include <geometry/area.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto radii = pluss::make_series({1.0, 2.0, 3.0});
  const auto areas = pluss::tils::parfor(radii, [](double r) { return circle_area(r); });
  for (const double area : areas.items<double>()) pluss::tils::println("area: {:.4f}", area);
}
```

The first build compiles; the second has nothing to do.

```bash
pluss build --project
```

```bash
pluss build --project
```

### Example 2: building one target, and seeing what was made

`--build-dir` puts the results where you can look at them.

`plussmap.toml`:

```toml
[project]
name = "bank"

[target.money]
type = "static"
sources = ["money.cpp"]

[target.teller]
sources = ["teller.cpp"]
deps = ["money", "pluss"]

[target.audit]
sources = ["audit.cpp"]
deps = ["money", "pluss"]
```

`money.h`:

```cpp
#pragma once
long cents(double amount);
```

`money.cpp`:

```cpp
#include "money.h"
long cents(double amount) { return static_cast<long>(amount * 100 + 0.5); }
```

`teller.cpp`:

```cpp
#include "money.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto deposits = pluss::make_series({12.34, 0.50, 7.00});
  long total = 0;
  for (const double amount : deposits.items<double>()) total += cents(amount);
  pluss::tils::println("deposited: {} cents", total);
}
```

`audit.cpp`:

```cpp
#include "money.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto fees = pluss::make_series({0.99, 1.25});
  pluss::tils::println("largest fee: {} cents", cents(fees.max().item<double>()));
}
```

Naming `teller` with `--target` builds it and the library it depends on, and leaves `audit` alone.

```bash
pluss build --target teller --build-dir out
```

```text
[  1/5] compile money: money.cpp
[  2/5] library money
[  3/5] precompile headers for teller
[  4/5] compile teller: teller.cpp
[  5/5] link teller
pluss: built 5 steps (0 already up to date)
```

```bash
ls out/bin out/lib
```

```text
out/bin:
teller
teller.how
teller.list

out/lib:
libmoney.a
libmoney.a.how
libmoney.a.list
```

Building everything afterwards adds only what is missing.

```bash
pluss build --project --build-dir out
```

```text
[  6/7] compile audit: audit.cpp
[  7/7] link audit
pluss: built 2 steps (5 already up to date)
```

```bash
ls out/bin
```

```text
audit
audit.how
audit.list
teller
teller.how
teller.list
```

### Example 3: release and debug builds

`src/main.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
#ifdef NDEBUG
  const char* checks = "off";
#else
  const char* checks = "on";
#endif
  const auto x = pluss::make_series({1.0, 2.0, 3.0});
  pluss::tils::println("checks are {}, sum {}", checks, x.sum().item<double>());
}
```

```bash
pluss build --project --release
```

```bash
pluss run --project --release
```

```text
checks are off, sum 6
```

```bash
pluss run --project --debug
```

```text
checks are on, sum 6
```

### Example 4: finding every failure at once

Normally a build stops at the first file that fails. `-k` carries on, which is useful after a large change.

`plussmap.toml`:

```toml
[project]
name = "two_faults"

[target.first]
sources = ["first.cpp"]

[target.second]
sources = ["second.cpp"]
```

`first.cpp`:

```cpp
int main() { return missing_one; }
```

`second.cpp`:

```cpp
int main() { return missing_two; }
```

```bash
pluss build --project -k --jobs 1
```

```text
[  1/4] compile second: second.cpp
~/build4/second.cpp:1:21: error: use of undeclared identifier 'missing_two'
    1 | int main() { return missing_two; }
      |                     ^~~~~~~~~~~
1 error generated.
pluss: failed: compile second: second.cpp
[  2/4] compile first: first.cpp
~/build4/first.cpp:1:21: error: use of undeclared identifier 'missing_one'
    1 | int main() { return missing_one; }
      |                     ^~~~~~~~~~~
1 error generated.
pluss: failed: compile first: first.cpp
pluss: the build failed (2 steps failed, 2 not attempted)
```

The command ends with exit code 1.

## See also

[`pluss run`](cli-run.md) · [`pluss test`](cli-test.md) · [`plussmap.toml`](cli-project-file.md)

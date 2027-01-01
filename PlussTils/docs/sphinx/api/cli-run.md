# pluss run

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss run` builds a program and runs it, in one step. Give it source files and each is a program of its own. In a
project's folder, `--target` names the programs to run and `--project` runs the whole project, each built with everything
it needs. Naming nothing is an error: there is nothing to run.

## Usage

```text
pluss run program.cpp [more.cpp ...] [options] [-- arguments]
pluss run --target name ... [options] [-- arguments]
pluss run --project [options] [-- arguments]
pluss run program.cpp --project folder [--target library ...] [options] [-- arguments]
```

Files end in `.cpp`, `.cc`, `.cxx` or `.pls`. Each file named is a program of its own and needs its own `main()`. The first
argument that is neither an option nor a source file starts your program's arguments, and so does `--`; write `--`
whenever an argument looks like an option or a source file. A name without its extension is the file of that name
(`pluss run hello` runs `hello.cpp`). A file that has not changed since it was last built is only run, not built again.

Files are one-offs: they are built with nothing from a project, even when you are in a project's folder. `--target` and
`--project` work from a project's folder and use its `plussmap.toml`. `--target name ...` builds and runs those programs,
each named by its target or its file (`a.cpp`), with everything they depend on. `--project` builds the whole project if
it is not built yet and runs every program in it except those marked `default = false`. A file does not mix with
`--target` or `--project`, and `--target` and `--project` do not mix either.

Several programs, whether files or the project's targets (`--target a b c`), are built and run one after another, stopping at
the first that fails; `--parallel` runs them at the same time instead. A file ending in `.pls`, or a `.cpp` that includes `<pluss/tils/niche.h>`, may use the `let` forms: typed
declarations, several results bound at once (`let x, y = compute();`, with `let _, y = compute();` to discard one) and
`out.format("{name} is {age + 1:>3}")`, where each `{expression:spec}` reads its value from your code (`{x=}` prints
`x=3`, and `{x:{width}.{prec}f}` takes a computed width). `pluss` translates them to C++20 in the build cache; a project
may list `.pls` sources in `plussmap.toml`.

**Options for source files**

| Option | Meaning |
|---|---|
| `--release` | optimise fully, with no debug information |
| `--debug` | no optimisation, with debug information (without either flag the build is optimised and keeps readable stack traces) |
| `--jobs N` | how many files to compile at once, 1 to 256 (default: the number of cores, up to 8) |
| `--compiler path` | the C++ compiler to build with: a name on the path, or the path to it. The same as `CXX` for this command; it wins over `CXX` and over `compiler` in `plussmap.toml` |
| `--clean` | discard the cached build and compile everything again |
| `--verbose` | show the build as it happens |
| `--parallel` | with several programs (files, `--target` names, or the whole `--project`), run them at the same time. Each line is printed as the program writes it, after the program's name. A program that fails does not stop the others: all of them finish, each failure is listed, and the exit code is the first failure's. Programs share nothing, so one that needs another's output or result is not for `--parallel` |
| `--report` | also write `<program>-report.html` here: everything printed, with its tables and plots |
| `--report=page.html` | the same, under a name you choose (one program only). Tables and plots go into the page instead of opening windows |
| `--project` | from a project's folder, run every program of the project that is not marked `default = false` |
| `--project folder` | build the file against the libraries of the project in that folder, without adding it to `plussmap.toml` |
| `--target name` | with `--project`, a library to link, given once for each; without it, the library called `pluss` is linked when there is one, otherwise all of them |
| `--` | everything after it belongs to your program |

**Options for a project**

| Option | Meaning |
|---|---|
| `folder` | the project's folder, when it is not the current one. Without it `pluss` looks for a `plussmap.toml` in this folder and above, and otherwise for a folder laid out as `src/`, `lib/`, `include/` and `tests/` |
| `--project folder` | the project to use when you are not inside it; with `pluss run file.cpp` it names the project whose libraries the file is built against |
| `--target name ...` | which targets to use. Every word after it is a target, written as its name or as its file (`--target a b`, `--target a.cpp b.cpp`). `pluss build` also takes target names and files as plain words; whatever `pluss run` takes, `pluss build` takes, and `run` goes on to run each program in the order named |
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
| `--` | everything after it is given to your program, after the target's own `args` |

A folder that has only a `CMakeLists.txt` is built with CMake, and then only `--target`, `--build-dir`, `--jobs` (1 to 256),
`--release`, `--debug`, `--clean` and `--verbose` are used.

## Exit codes

| Code | Meaning |
|---|---|
| your program's | `pluss run` ends with the exit code of your program, so a script can test it |
| `1` | the build failed; the compiler's messages are printed |
| `2` | the command line is wrong, or `plussmap.toml` is |

When it fails, [`pluss chronicle`](cli-chronicle.md) explains the last failure and [`pluss doctor`](cli-doctor.md)
checks that this machine can build.

## A file of your own against a project

`pluss run file.cpp --project folder` builds the file against that project's libraries, from anywhere, without adding
it to the project file. It links the library called `pluss` when the project has one, and otherwise all its libraries.
It runs in the folder you are in.

`../shapes/plussmap.toml`:

```toml
[project]
name = "shapes"

[target.core]
type = "static"
sources = ["src/*.cpp"]
```

`try.cpp`:

```cpp
#include <iostream>
#include <shapes/area.h>

int main(int argc, char** argv) {
  std::cout << "area " << area(7) << (argc > 1 ? argv[1] : "") << std::endl;
}
```

```bash
pluss run try.cpp --project ../shapes
```

```text
area 49
```

```bash
pluss run try.cpp --project ../shapes -- " tiles"
```

```text
area 49 tiles
```

```bash
pluss run --project ../shapes
```

```text
pluss run: --project goes with a source file (pluss run file.cpp --project folder)
```

The command ends with exit code 2.

## What it does for you

- **Finds the rest of your program.** For every local header the file includes, the `.cpp` that implements it (beside
  the header, or at the same place under `src/`) is compiled and linked too.
- **Rebuilds only what changed**, deciding from the contents of files and not their timestamps.
- **Leaves your folder alone.** Objects and programs go into a cache folder (`PLUSS_CACHE_DIR` moves it).

## Examples

### Example 1: one file

`hello.cpp`:

```cpp
#include <pluss/pluss.h>
#include <iostream>

int main() {
  const auto x = pluss::make_series({1.0, 2.0, 3.0, 4.0});
  std::cout << "mean: " << x.mean().item<double>() << '\n';
}
```

```bash
pluss run hello.cpp
```

```text
mean: 2.5
```

Running it again compiles nothing, because nothing changed.

```bash
pluss run hello.cpp
```

```text
mean: 2.5
```

### Example 2: arguments and the exit code

Words after the file name, or after `--`, are given to your program. Use `--` when an argument looks like an option or
a source file.

`add.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  std::vector<double> numbers;
  for (int i = 1; i < argc; ++i) {
    std::cout << "argument " << i << ": " << argv[i] << '\n';
    if (argv[i][0] != '-') numbers.push_back(std::stod(argv[i]));
  }
  const double total = pluss::make_series(numbers).sum().item<double>();
  std::cout << "total: " << total << '\n';
  return total > 10 ? 3 : 0;
}
```

```bash
pluss run add.cpp 1.5 2 3
```

```text
argument 1: 1.5
argument 2: 2
argument 3: 3
total: 6.5
```

```bash
pluss run add.cpp -- --verbose 20 1
```

```text
argument 1: --verbose
argument 2: 20
argument 3: 1
total: 21
```

The command ends with exit code 3.

The second program returned 3, so `pluss run` did too. `--verbose` came after `--`, so it reached the program instead
of changing the build.

### Example 3: a program with its own headers

Name only the file with `main()`. `stats.cpp` is found because `main.cpp` includes `stats.h`.

`stats.h`:

```cpp
#pragma once
#include <pluss/pluss.h>

double range_of(const pluss::Series& x);
```

`stats.cpp`:

```cpp
#include "stats.h"

double range_of(const pluss::Series& x) {
  return x.max().item<double>() - x.min().item<double>();
}
```

`main.cpp`:

```cpp
#include "stats.h"
#include <iostream>

int main() {
  std::cout << "range: " << range_of(pluss::make_series({4.0, 9.0, -2.0, 7.0})) << '\n';
}
```

```bash
pluss run main.cpp
```

```text
range: 11
```

The same holds for a project with `include/` and `src/` folders: `include/shop/price.h` is matched with
`src/shop/price.cpp` or `src/price.cpp`.

`include/shop/price.h`:

```cpp
#pragma once

double with_tax(double price);
```

`src/shop/price.cpp`:

```cpp
#include <shop/price.h>

double with_tax(double price) { return price * 1.15; }
```

`checkout.cpp`:

```cpp
#include <shop/price.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto basket = pluss::make_series({120.0, 80.0});
  pluss::tils::println("to pay: {}", with_tax(basket.sum().item<double>()));
}
```

```bash
pluss run checkout.cpp
```

```text
to pay: 229.99999999999997
```

### Example 4: several programs, one after another or together

Each file named has its own `main()`.

`north.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "north: 41 orders\n"; }
```

`south.cpp`:

```cpp
#include <iostream>
int main() {
  std::cout << "south: 17 orders\n";
  return 2;
}
```

`east.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "east: 28 orders\n"; }
```

Without `--parallel` they run in turn and stop at the first that fails, so `east.cpp` is never run here.

```bash
pluss run north.cpp south.cpp east.cpp
```

```text
pluss: running north.cpp
north: 41 orders
pluss: running south.cpp
south: 17 orders
```

The command ends with exit code 2.

With `--parallel` all run at the same time. Each line is printed as the program writes it, after the program's name, so
lines of two programs never mix; which program's line comes first can differ from one run to the next. A program that
fails does not stop the others: all three finish, the failure is listed, and the exit code is the first failure's.

```bash
pluss run --parallel north.cpp south.cpp east.cpp
```

```text
[south] south: 17 orders
[east ] east: 28 orders
[north] north: 41 orders
pluss: south failed (exit code 2)
pluss: 2 of 3 programs finished without an error
```

The command ends with exit code 2.

### Example 5: a report of a run

`--report` saves what the program printed, and every table and plot it showed, to one page you can keep or send.

`summary.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/datastore.h>
#include <iostream>

int main() {
  auto sales = pluss::loader::datastore("sales").frame();
  std::cout << "cases: " << sales.ncases() << '\n';
  sales.head(5).show();
  sales.plot().line("month", "revenue").show();
}
```

```bash
pluss run --report summary.cpp
```

```text
cases: 24
pluss: wrote the report to ~/run6/summary-report.html (2 tables and plots, exit code 0)
```

```bash
pluss run --report=october.html summary.cpp
```

```text
cases: 24
pluss: wrote the report to ~/run6/october.html (2 tables and plots, exit code 0)
```

```bash
ls *.html
```

```text
october.html
summary-report.html
```

### Example 6: the program of a project

In a folder with a `plussmap.toml`, or laid out as `src/` and `lib/`, `pluss run` needs no file name. With several
programs, say which.

`plussmap.toml`:

```toml
[project]
name = "greet"

[target.hello]
sources = ["hello.cpp"]
deps = ["pluss"]
args = ["--name", "Kofi"]

[target.bye]
sources = ["bye.cpp"]
deps = ["pluss"]
```

`hello.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main(int argc, char** argv) {
  std::string line = "hello";
  for (int i = 1; i < argc; ++i) line += std::string(" ") + argv[i];
  pluss::tils::println("{}", line);
}
```

`bye.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto farewells = pluss::make_note({"bye"});
  pluss::tils::println("{}", farewells.at(0));
}
```

```bash
pluss run --project
```

```text
pluss run: several programs exist; choose one with --target:
  hello
  bye
```

The command ends with exit code 2.

```bash
pluss run --target hello
```

```text
hello --name Kofi
```

```bash
pluss run --target hello -- --loud
```

```text
hello --name Kofi --loud
```

```bash
pluss run --target bye
```

```text
bye
```

The `args` of the target are given first, and your own words follow them.

### Example 7: when it does not build

`oops.cpp`:

```cpp
#include <pluss/pluss.h>
#include <iostream>

int main() {
  const auto x = pluss::make_series({1.0, 2.0});
  std::cout << x.average() << '\n';
}
```

```bash
pluss run oops.cpp
```

```text
~/run8/oops.cpp:6:18: error: no member named 'average' in 'pluss::codem::Series'
    6 |   std::cout << x.average() << '\n';
      |                ~ ^
1 error generated.

pluss: the build of oops.cpp failed.
```

The command ends with exit code 1.

To list errors without running anything, use [`pluss check`](cli-check.md).

## See also

[`pluss build`](cli-build.md) · [`pluss check`](cli-check.md) · [`plussmap.toml`](cli-project-file.md)

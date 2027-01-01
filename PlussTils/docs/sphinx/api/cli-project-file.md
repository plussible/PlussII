# plussmap.toml

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

One file at the top of a project says what to build. It names the targets and what each is made of; `pluss` works out
the order, builds as much at once as the machine takes, and rebuilds only what a change affects.

## The short form

A file that names no target takes them from the folders:

| Folder | What it holds |
|---|---|
| `src/` | the program: `src/main.cpp` and every other source beside or below it |
| `include/` | headers, on the include path of every target |
| `lib/<name>/` | a library of its own |
| `tests/` | one test for each file with a `main()` |

A source added later is built without touching the file. Write `[target.<name>]` tables when you want something else;
once there is one, no target is taken from the folders.

`include/` is on the include path in both forms. One entry reaches every folder below it: write the path from
`include/`, so `include/folder1/subfolder1/one.h` is `#include <folder1/subfolder1/one.h>`. To write `<one.h>` alone,
list that folder too, as `include = ["include/folder1/subfolder1"]` under `[all]`.

## The tables

| Table | What it says |
|---|---|
| `[project]` | `name`, `standard` (the C++ standard, 20 unless said), `deps` (what every target depends on) and `requires` (the oldest `pluss` that can build it), `prefix` (one folder where the libraries that no `[dependency]` table places are installed, or the variable `PLUSS_PREFIX` when the file names none: a name in `deps` that is no target is discovered there, see [Installed libraries](../manual/pluss_build/08_installed_libraries.md)), `compiler` (the C++ compiler to build with: a name on the path, or a path, read from the project's folder when it is relative; `--compiler` and `CXX` name another for one command) `include` (folders or patterns whose own `plussmap.toml` joins this project, see [Many folders](../manual/pluss_build/09_many_folders.md)) and `unlisted-ok` (patterns of example and test files that no target builds on purpose, which [`pluss build --unlisted`](cli-build.md) then leaves out of its list) |
| `[all]` | settings added to every target |
| `[libraries]`, `[executables]`, `[tests]` | one line for each library, program or test: `name = ["what it depends on"]`; its source is `<folder>/<name>.cpp`, with `folder` (`src`, `app` and `tests` by default) and `extension` (`.cpp`) as the two words that are not names; see [Shorter ways to write the same map](../manual/pluss_build/05_libraries.md) |
| `[target.name]` | one library, program or test |
| `[programs.name]` | one program or test for every file that matches; `{file}` in its `name` is the file's name, `{folder}` the folder it lies in and `{path}` its whole path below the project, with `_` for each `/`; `each` may use `**`, and a pattern that matches no file yet adds nothing and is noted. `mains = true` makes only the files that define `main()` programs, and with no `each` it takes `src/**/*.cpp` (or `*.cpp` when there is no `src/`); the other files the patterns match are compiled once, into a library called `<group>_shared` that every program of the group links (see [chapter 4 of the build guide](../manual/pluss_build/04_programs_tests.md)) |
| `[dependency.name]` | something not built here: a `prefix` that `pluss` reads ([Installed libraries](../manual/pluss_build/08_installed_libraries.md)), libraries to link, a `pkg-config` name, or [source from elsewhere](cli-dependencies.md). Keys beside `prefix`: `components`, `version`, `optional` |
| `[check.name]` | something the machine may have, [tried by compiling](cli-checks.md) |
| `[platform.name]` | [another machine](cli-platforms.md) to build for, with `--platform` |
| `[generate.name]` | a file made before compiling, from a template (`template`, `output`, `values`) or by a command (`command`, `inputs`, `outputs`); see below |
| `[profile.name]` | a way of building, chosen with `--profile name` |
| `[option.name]` | a part that can be left out, with `--with` and `--without` |
| `[pack]` | a download of ready-made third-party libraries |
| `[package]` | what [`pluss package`](cli-package.md) puts in a zip |

| Key of a target | Meaning |
|---|---|
| `type` | `executable` (the default), `static`, `shared`, `module` or `test`. A `module` is a library another program loads by its own name, `name.so` (`name.pyd` on Windows), such as a Python extension |
| `sources`, `exclude` | patterns: `*` stays within a folder, `**` crosses folders |
| `deps` | other targets, dependencies, and `pluss` for PlussII |
| `proto` | `.proto` files: `protoc` (the program named by the environment variable `PROTOC`, else `protoc` on the path) writes their C++ into the folder of generated files, the target compiles it, and the folder is added to the include path of the target and of what uses it. The target needs no `sources`, and depends on `protobuf` |
| `option` | the name of an option that builds this target; a plain build leaves it out unless `--with name` is given. The option need not be declared, and is off unless it is turned on. Naming the target builds it whatever the option says |
| `include`, `define`, `flags`, `link` | for this target; the `public-` forms also reach whatever depends on it |
| `objcxx-flags`, `cuda-flags` | flags for the Objective-C++ files and for the CUDA files of this target only |
| `args`, `cwd` | what `pluss run` and `pluss test` give the program, and where |
| `needs` | generators to run first |
| `default` | `false` leaves it out unless it is named |
| `timeout`, `expect-fail`, `serial` | how [`pluss test`](cli-test.md) runs it |

A table such as `[target.name.macos]`, `.linux` or `.windows` adds to a target on that system only. In values,
`${project}`, `${build}`, `${gen}`, `${env:NAME}`, `${env:NAME:-fallback}`, `${pack}` and `${target:name}` stand for
what they say.

## Examples

### Example 1: a library, a program, a test and PlussII

`plussmap.toml`:

```toml
[project]
name = "inventory"

[target.stock]
type = "static"
sources = ["src/stock.cpp"]
public-include = ["include"]          # also given to whatever depends on stock
deps = ["pluss"]

[target.inventory]
sources = ["src/main.cpp"]
deps = ["stock"]

[target.stock_test]
type = "test"
sources = ["tests/stock_test.cpp"]
deps = ["stock"]
```

`include/stock.h`:

```cpp
#pragma once
double units_on_hand();
```

`src/stock.cpp`:

```cpp
#include <stock.h>
#include <pluss/pluss.h>
double units_on_hand() { return pluss::make_series({12.0, 30.0, 8.0}).sum().item<double>(); }
```

`src/main.cpp`:

```cpp
#include <stock.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() { pluss::tils::println("units: {}", units_on_hand()); }
```

`tests/stock_test.cpp`:

```cpp
#include <stock.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto expected = pluss::make_series({20.0, 30.0}).sum().item<double>();
  return units_on_hand() == expected ? 0 : 1;
}
```

```bash
pluss run --project
```

```text
units: 50
```

```bash
pluss test
```

```text
passed  stock_test
1 of 1 tests passed
```

### Example 2: a program for every file

Adding an example is adding a file. These are built only when asked for.

`plussmap.toml`:

```toml
[project]
name = "recipes"

[programs.examples]
each = ["examples/*.cpp"]
exclude = ["examples/draft_*"]
name = "example_{file}"
default = false
deps = ["pluss"]
```

`examples/soup.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto grams = pluss::make_series({500.0, 120.0, 30.0});
  pluss::tils::println("soup: {} g in the pot", grams.sum().item<double>());
}
```

`examples/bread.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto flour = pluss::make_series({500.0});
  pluss::tils::println("bread: {} g of water", (flour * 0.65).sum().item<double>());
}
```

`examples/draft_cake.cpp`:

```cpp
this file is not finished
```

```bash
pluss run --target example_soup
```

```text
soup: 650 g in the pot
```

```bash
pluss run --target example_bread
```

```text
bread: 325 g of water
```

```bash
pluss run --target example_draft_cake
```

```text
pluss: there is no target 'example_draft_cake' (the targets are: example_bread, example_soup)
```

The command ends with exit code 2.

### Example 3: settings, and a part that can be left out

`default` lists the systems where an option is on. `[x.option]` adds to `[x]` when it is on, `[x.no-option]` when it is
off. A target of its own that only the option builds is written `default = false` in the target and `default = true` in its
`[target.x.option]` table.

`plussmap.toml`:

```toml
[project]
name = "feature"

[option.colour]
default = ["macos", "linux", "windows"]

[target.app]
sources = ["main.cpp"]
deps = ["pluss"]
define = ["GREETING=\"${env:GREETING:-hello}\""]

[target.app.colour]
define = ["COLOUR=1"]

[target.app.no-colour]
define = ["COLOUR=0"]
```

`main.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto visits = pluss::make_series({3.0, 5.0});
  pluss::tils::println("{}, {} visits, colour {}", GREETING, visits.sum().item<double>(), COLOUR ? "on" : "off");
}
```

```bash
pluss run --project
```

```text
[  2/3] compile app: main.cpp
[  3/3] link app
pluss: built 2 steps (1 already up to date)
hello, 8 visits, colour on
```

```bash
pluss run --project --without colour
```

```text
hello, 8 visits, colour off
```

```bash
GREETING=akwaaba pluss run --project
```

```text
[  2/3] compile app: main.cpp
[  3/3] link app
pluss: built 2 steps (1 already up to date)
akwaaba, 8 visits, colour on
```

### The keys of a generator

| Key | Meaning | When to use it |
|---|---|---|
| `template`, `output`, `values` | a text file with `@NAME@` marks, the file to write, and a table of the values for the marks (strings or numbers) | a header or source file stamped with a version, a name or a switch |
| `command` | a program and its arguments, as a list. `${target:name}` in it is the built program of that target, which is built first | a file made by a tool (a code generator, a script) |
| `inputs` | the files the command reads, from the project's folder; the command runs again when one changes | the command's result depends on files |
| `outputs` | the files the command makes. A relative name is inside the folder `pluss` keeps generated files in, written `${gen}` in values | a command that makes more than one file |

A generator runs before the compiles of the targets that name it in `needs`; one that uses no built program of the project also runs before every target. A generator has either `template` or `command`, never both, and names what it makes in `output` or `outputs`. A file is rewritten only when its contents change, so a build that changes nothing stays up to date.

### Example 4: a generated header

A template is filled in with values. A file is rewritten only when its contents change.

`plussmap.toml`:

```toml
[project]
name = "stamped"

[generate.version]
template = "version.h.in"
output = "stamped/version.h"
values = { VERSION = "3.2", NAME = "stamped" }

[target.stamped]
sources = ["main.cpp"]
deps = ["pluss"]
needs = ["version"]
```

`version.h.in`:

```text
#pragma once
#define APP_NAME "@NAME@"
#define APP_VERSION "@VERSION@"
```

`main.cpp`:

```cpp
#include <stamped/version.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto build = pluss::make_note({APP_NAME, APP_VERSION});
  pluss::tils::println("{} {}", build.at(0), build.at(1));
}
```

```bash
pluss run --project
```

```text
stamped 3.2
```

### Example 5: a way of building of your own

`plussmap.toml`:

```toml
[project]
name = "careful"

[profile.checked]
flags = ["-O1", "-g", "-fsanitize=address"]
link = ["-fsanitize=address"]

[target.careful]
sources = ["main.cpp"]
```

`main.cpp`:

```cpp
#include <iostream>
#include <vector>
int main() {
  std::vector<int> values = {1, 2, 3};
  std::cout << "sum " << values[0] + values[1] + values[2] << '\n';
}
```

```bash
pluss run --project --profile checked
```

```text
sum 6
```

### Example 6: mistakes are named before anything is built

`plussmap.toml`:

```toml
[project]
name = "typo"

[target.app]
sauces = ["main.cpp"]
```

`main.cpp`:

```cpp
int main() {}
```

```bash
pluss build --project
```

```text
pluss: plussmap.toml:5: unknown key 'sauces' in [target.app] (it takes: args, cwd, default, define, deps, exclude, flags, include, link, linux, macos, needs, objcxx-flags, pch, public-define, public-flags, public-include, public-link, sources, standard, type, windows)
```

The command ends with exit code 2.

`plussmap.toml`:

```toml
[project]
name = "missing"

[target.app]
sources = ["main.cpp"]
deps = ["storage"]
```

`main.cpp`:

```cpp
int main() {}
```

```bash
pluss build --project
```

```text
pluss: plussmap.toml:4: target 'app' depends on 'storage', which is neither a target nor a dependency
```

The command ends with exit code 2.

### Example 7: only the project

No target is written: the folders say what to build.

`plussmap.toml`:

```toml
[project]
name = "sms_intelligence"
deps = ["pluss"]
```

`include/dataset.h`:

```cpp
#pragma once
#include <pluss/pluss.h>
pluss::Series lengths();
```

`src/dataset.cpp`:

```cpp
#include <dataset.h>
pluss::Series lengths() { return pluss::make_series({11.0, 42.0, 7.0}); }
```

`src/main.cpp`:

```cpp
#include <dataset.h>
#include <iostream>

int main() { std::cout << "characters: " << lengths().sum().item<double>() << std::endl; }
```

```bash
pluss run --project
```

```text
characters: 60
```

### Example 8: the oldest `pluss` a project needs

An older `pluss` says what is missing instead of stopping at a key it does not know.

`plussmap.toml`:

```toml
[project]
name = "newer"
requires = "99.0"

[target.newer]
sources = ["main.cpp"]
```

```bash
pluss build --project
```

```text
pluss: plussmap.toml: this project needs pluss 99.0 or newer, and this is pluss 0.0.7 (pluss update)
```

The command ends with exit code 2.

### Example 9: the same file name in two folders

Two folders each hold a `first.cpp`. `{folder}` in the name keeps their programs apart, and one group covers every folder that is added later.

`plussmap.toml`:

```toml
[project]
name = "folders"

[programs.examples]
each = ["examples/*/*.cpp"]
name = "{folder}_{file}"
default = false
```

`examples/soups/first.cpp`:

```cpp
#include <iostream>

int main() { std::cout << "soup, first" << std::endl; }
```

`examples/breads/first.cpp`:

```cpp
#include <iostream>

int main() { std::cout << "bread, first" << std::endl; }
```

```bash
pluss run --target breads_first
```

```text
bread, first
```

```bash
pluss run --target first
```

```text
pluss: there is no target 'first' (the targets are: breads_first, soups_first)
```

The command ends with exit code 2.

## Third-party libraries as a download

A `[pack]` table names an archive of ready-made libraries for each system. `pluss` downloads it once, checks it against
its SHA-256, and `${pack}` stands for where it was unpacked. `PLUSS_DEPS` names a folder to use instead.

```toml
[pack]
name = "libs-1"
url = "https://example.com/libs-1-${host}.tar.gz"
sha256 = { "Darwin-arm64" = "…", "Linux-x86_64" = "…", "Windows-AMD64" = "…" }
```

## See also

[`pluss build`](cli-build.md) · [`pluss init`](cli-init.md) · [`pluss package`](cli-package.md)

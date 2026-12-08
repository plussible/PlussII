# pluss.toml

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

One file at the top of a project says what to build. It names the targets and what each is made of; `pluss` works out
the order, builds as much at once as the machine takes, and rebuilds only what a change affects.

## The tables

| Table | What it says |
|---|---|
| `[project]` | `name`, and `standard` (the C++ standard, 20 unless said) |
| `[all]` | settings added to every target |
| `[target.name]` | one library, program or test |
| `[programs.name]` | one program or test for every file that matches |
| `[dependency.name]` | something not built here: libraries to link, or a `pkg-config` name |
| `[generate.name]` | a file made before compiling, from a template or by a command |
| `[profile.name]` | a way of building, chosen with `--profile name` |
| `[option.name]` | a part that can be left out, with `--with` and `--without` |
| `[pack]` | a download of ready-made third-party libraries |
| `[package]` | what [`pluss package`](cli-package.md) puts in a zip |

| Key of a target | Meaning |
|---|---|
| `type` | `executable` (the default), `static`, `shared` or `test` |
| `sources`, `exclude` | patterns: `*` stays within a folder, `**` crosses folders |
| `deps` | other targets, dependencies, and `pluss` for PlussII |
| `include`, `define`, `flags`, `link` | for this target; the `public-` forms also reach whatever depends on it |
| `args`, `cwd` | what `pluss run` and `pluss test` give the program, and where |
| `needs` | generators to run first |
| `default` | `false` leaves it out unless it is named |

A table such as `[target.name.macos]`, `.linux` or `.windows` adds to a target on that system only. In values,
`${project}`, `${build}`, `${gen}`, `${env:NAME}`, `${env:NAME:-fallback}`, `${pack}` and `${target:name}` stand for
what they say.

## Examples

### Example 1: a library, a program, a test and PlussII

`pluss.toml`:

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
#include <iostream>
int main() { std::cout << "units: " << units_on_hand() << '\n'; }
```

`tests/stock_test.cpp`:

```cpp
#include <stock.h>
int main() { return units_on_hand() == 50.0 ? 0 : 1; }
```

```bash
pluss run
```

```text
[  1/5] precompile headers for stock
[  2/5] compile inventory: src/main.cpp
[  3/5] compile stock: src/stock.cpp
[  4/5] library stock
[  5/5] link inventory
pluss: built 5 steps (0 already up to date)
units: 50
```

```bash
pluss test
```

```text
[  4/5] compile stock_test: tests/stock_test.cpp
[  5/5] link stock_test
pluss: built 2 steps (3 already up to date)
passed  stock_test
1 of 1 tests passed
```

### Example 2: a program for every file

Adding an example is adding a file. These are built only when asked for.

`pluss.toml`:

```toml
[project]
name = "recipes"

[programs.examples]
each = ["examples/*.cpp"]
exclude = ["examples/draft_*"]
name = "example_{file}"
default = false
```

`examples/soup.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "soup\n"; }
```

`examples/bread.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "bread\n"; }
```

`examples/draft_cake.cpp`:

```cpp
this file is not finished
```

```bash
pluss run --target example_soup
```

```text
[  1/2] compile example_soup: examples/soup.cpp
[  2/2] link example_soup
pluss: built 2 steps (0 already up to date)
soup
```

```bash
pluss run --target example_bread
```

```text
[  1/2] compile example_bread: examples/bread.cpp
[  2/2] link example_bread
pluss: built 2 steps (0 already up to date)
bread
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
off.

`pluss.toml`:

```toml
[project]
name = "feature"

[option.colour]
default = ["macos", "linux", "windows"]

[target.app]
sources = ["main.cpp"]
define = ["GREETING=\"${env:GREETING:-hello}\""]

[target.app.colour]
define = ["COLOUR=1"]

[target.app.no-colour]
define = ["COLOUR=0"]
```

`main.cpp`:

```cpp
#include <iostream>
int main() { std::cout << GREETING << ", colour " << (COLOUR ? "on" : "off") << '\n'; }
```

```bash
pluss run
```

```text
[  1/2] compile app: main.cpp
[  2/2] link app
pluss: built 2 steps (0 already up to date)
hello, colour on
```

```bash
pluss run --without colour
```

```text
[  1/2] compile app: main.cpp
[  2/2] link app
pluss: built 2 steps (0 already up to date)
hello, colour off
```

```bash
GREETING=akwaaba pluss run
```

```text
[  1/2] compile app: main.cpp
[  2/2] link app
pluss: built 2 steps (0 already up to date)
akwaaba, colour on
```

### Example 4: a generated header

A template is filled in with values. A file is rewritten only when its contents change.

`pluss.toml`:

```toml
[project]
name = "stamped"

[generate.version]
template = "version.h.in"
output = "stamped/version.h"
values = { VERSION = "3.2", NAME = "stamped" }

[target.stamped]
sources = ["main.cpp"]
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
#include <iostream>
int main() { std::cout << APP_NAME << ' ' << APP_VERSION << '\n'; }
```

```bash
pluss run
```

```text
[  1/3] generate version
[  2/3] compile stamped: main.cpp
[  3/3] link stamped
pluss: built 3 steps (0 already up to date)
stamped 3.2
```

### Example 5: a way of building of your own

`pluss.toml`:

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
pluss run --profile checked
```

```text
[  1/2] compile careful: main.cpp
[  2/2] link careful
pluss: built 2 steps (0 already up to date)
sum 6
```

### Example 6: mistakes are named before anything is built

`pluss.toml`:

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
pluss build
```

```text
pluss: pluss.toml:5: unknown key 'sauces' in [target.app] (it takes: args, cwd, default, define, deps, exclude, flags, include, link, linux, macos, needs, objcxx-flags, pch, public-define, public-flags, public-include, public-link, sources, standard, type, windows)
```

The command ends with exit code 2.

`pluss.toml`:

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
pluss build
```

```text
pluss: pluss.toml:4: target 'app' depends on 'storage', which is neither a target nor a dependency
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

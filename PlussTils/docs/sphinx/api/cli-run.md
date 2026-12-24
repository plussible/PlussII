# pluss run

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss run` builds a program and runs it, in one step. Give it source files and each is a program of its own. Give it
nothing, in a project folder, and it builds the project's program with everything that program needs.

## Usage

```text
pluss run program.cpp [more.cpp ...] [options] [-- arguments]
pluss run [--target name] [options] [-- arguments]
```

| Option | Meaning |
|---|---|
| `--release`, `--debug` | the build type; without either, an optimised build that keeps readable stack traces |
| `--jobs N` | how many files to compile at once |
| `--clean` | discard the cached build and compile again |
| `--verbose` | show the build as it happens |
| `--parallel` | with several source files, run the programs at the same time |
| `--report`, `--report=page.html` | also write one page holding everything the program printed and showed |
| `--target name` | in a project, which program to run; with `--project`, a library to link, given once for each |
| `--project folder` | build the file against the libraries of the project in that folder |
| `--platform name` | in a project, build and run for a [`[platform.name]`](cli-platforms.md) |
| `--` | everything after it belongs to your program |

The exit code of `pluss run` is the exit code of your program. A build that fails prints the compiler's messages and
ends with exit code 1.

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

With `--parallel` all run at the same time. Each one's output is kept whole and printed in the order you named them,
under its name and exit code.

```bash
pluss run --parallel north.cpp south.cpp east.cpp
```

```text
== north.cpp (exit code 0)
north: 41 orders
== south.cpp (exit code 2)
south: 17 orders
== east.cpp (exit code 0)
east: 28 orders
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
pluss run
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

## A `.pls` file

A file that ends in `.pls` is C++ with a few additions that `pluss` translates before it compiles. `pluss run`,
[`pluss check`](cli-check.md) and a `[programs.name]` group of the [project file](cli-project-file.md) all take it. A
`.cpp` file whose first line is `// pluss:let` is translated the same way.

- **`let name = value;`** declares a name that cannot be assigned again; the type is the value's own, kept constant.
- **A `let` function returns several values.** `return a, b;` gives back a pair of results, and
  `let x, y = f();` binds each. A `_` in place of a name throws that result away.
- **`.format("...")` reads its names from your code.** In `out.format("{total:>8.1f}")`, `total` is an expression
  of yours and `>8.1f` is the spec. `{x=}` prints `x=` and then the value, `{n > 2 ? "many" : "few"}` may hold any
  expression, and `{x:{width}.{precision}f}` takes its width and precision from variables. `{{` and `}}` are
  literal braces. A pattern written with plain `{}` or `{N}` placeholders is left as it is.

### Example 8: several results from a function

`stats.pls`:

```cpp
#include <iostream>

let summary(const let& values) {
    return values.sum(), values.mean();
}

int main() {
    let values = pluss::make_series({2.0, 4.0, 6.0, 8.0});
    let total, average = summary(values);
    std::cout << "total " << total.item<double>() << ", average " << average.item<double>() << '\n';
}
```

```bash
pluss run stats.pls
```

```text
total 20, average 5
```

### Example 9: leaving a result out

`skip.pls` keeps the smallest and largest value and drops the mean with `_`:

```cpp
#include <iostream>

let spread(const let& values) {
    return values.min(), values.max(), values.mean();
}

int main() {
    let values = pluss::make_series({3.0, 9.0, 6.0});
    let low, high, _ = spread(values);
    std::cout << "range " << low.item<double>() << " to " << high.item<double>() << '\n';
}
```

```bash
pluss run skip.pls
```

```text
range 3 to 9
```

### Example 10: names inside a format pattern

`fstr.pls`:

```cpp
#include <pluss/tils/kit/output.h>
#include <iostream>

int main() {
    pluss::tils::OutputEngine out;
    double total = 8.0;
    int count = 3;
    int width = 9, precision = 2;
    std::cout << out.format("{count} values, total {total:>8.1f}") << '\n';
    std::cout << out.format("{total=}") << '\n';
    std::cout << out.format("mean {total / count:{width}.{precision}f}") << '\n';
    std::cout << out.format("{count > 2 ? \"many\" : \"few\"}") << '\n';
}
```

```bash
pluss run fstr.pls
```

```text
3 values, total      8.0
total=8
mean      2.67
many
```

## See also

[`pluss build`](cli-build.md) · [`pluss check`](cli-check.md) · [`plussmap.toml`](cli-project-file.md)

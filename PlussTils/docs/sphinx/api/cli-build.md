# pluss build

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss build` compiles and links a project without running it: every library and program, or only the targets you name,
with whatever they depend on. The project is a [`pluss.toml`](cli-project-file.md), or a folder laid out as `src/`,
`lib/`, `include/` and `tests/`.

## Usage

```text
pluss build [target ...] [options]
```

| Option | Meaning |
|---|---|
| `--release`, `--debug`, `--profile name` | which way to build; each is kept apart, so switching back costs nothing |
| `--with name`, `--without name` | turn one of the project's options on or off |
| `--jobs N` | how many files to compile at once |
| `-k`, `--keep-going` | carry on past a failure and report everything that fails |
| `--build-dir path` | put the results in a folder of your choosing |
| `--clean` | discard what was built and start again |
| `--verbose` | show every command as it runs |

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
#include <iostream>
int main() { std::cout << "area: " << circle_area(2.0) << '\n'; }
```

The first build compiles; the second has nothing to do.

```bash
pluss build
```

```text
[  1/4] compile geometry: lib/geometry/area.cpp
[  2/4] library geometry
[  3/4] compile build1: src/main.cpp
[  4/4] link build1
pluss: built 4 steps (0 already up to date)
```

```bash
pluss build
```

### Example 2: building one target, and seeing what was made

`--build-dir` puts the results where you can look at them.

`pluss.toml`:

```toml
[project]
name = "bank"

[target.money]
type = "static"
sources = ["money.cpp"]

[target.teller]
sources = ["teller.cpp"]
deps = ["money"]

[target.audit]
sources = ["audit.cpp"]
deps = ["money"]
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
#include <iostream>
int main() { std::cout << cents(12.34) << '\n'; }
```

`audit.cpp`:

```cpp
#include "money.h"
#include <iostream>
int main() { std::cout << cents(0.99) << '\n'; }
```

Naming `teller` builds it and the library it depends on, and leaves `audit` alone.

```bash
pluss build teller --build-dir out
```

```text
[  1/4] compile money: money.cpp
[  2/4] library money
[  3/4] compile teller: teller.cpp
[  4/4] link teller
pluss: built 4 steps (0 already up to date)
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
pluss build --build-dir out
```

```text
[  5/6] compile audit: audit.cpp
[  6/6] link audit
pluss: built 2 steps (4 already up to date)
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
#include <iostream>
int main() {
#ifdef NDEBUG
  std::cout << "checks are off\n";
#else
  std::cout << "checks are on\n";
#endif
}
```

```bash
pluss build --release
```

```text
[  1/2] compile build3: src/main.cpp
[  2/2] link build3
pluss: built 2 steps (0 already up to date)
```

```bash
pluss run --release
```

```text
checks are off
```

```bash
pluss run --debug
```

```text
[  1/2] compile build3: src/main.cpp
[  2/2] link build3
pluss: built 2 steps (0 already up to date)
checks are on
```

### Example 4: finding every failure at once

Normally a build stops at the first file that fails. `-k` carries on, which is useful after a large change.

`pluss.toml`:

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
pluss build -k --jobs 1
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

[`pluss run`](cli-run.md) · [`pluss test`](cli-test.md) · [`pluss.toml`](cli-project-file.md)

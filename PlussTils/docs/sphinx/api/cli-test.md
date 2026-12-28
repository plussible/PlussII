# pluss test

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss test` builds the project's tests and runs them, several at once. A test is an ordinary program: it passes when
its exit code is 0. No test framework is needed, and one you already use works as it is.

The results are printed in the order of the project, each as soon as the results before it are, so a run reads the same every time
however the tests finish.

## Usage

```text
pluss test [folder] [name ...] [options] [-- arguments]
```

Give words to run only the tests whose names contain one of them; naming a word also runs a test marked
`default = false`.

| Option | Meaning |
|---|---|
| `folder` | the project's folder, when it is not the current one |
| `--project folder` | the project to test, when the command is started outside it |
| `name ...` | run only the tests whose names contain one of these words |
| `--release`, `--debug` | optimise fully, or build with debug information and no optimisation |
| `--profile name` | `relwithdebinfo` (the default), `release`, `debug`, `asan`, `tsan`, `ubsan`, or a `[profile.name]` of `plussmap.toml` |
| `--with name`, `--without name` | turn an `[option.name]` of `plussmap.toml` on or off |
| `--platform name` | build and run the tests for a [`[platform.name]`](cli-platforms.md) |
| `--build-dir path` | put the build in this folder instead of the cache |
| `--clean` | discard what was built and start again |
| `--verbose` | show every command as it runs |
| `-k`, `--keep-going` | carry on past a failed step and report every failure |
| `--jobs N` | how many files to compile at once, and how many tests to run at once, 1 to 999 |
| `--compiler path` | the C++ compiler to build with: a name on the path, or the path to it. The same as `CXX` for this command; it wins over `CXX` and over `compiler` in `plussmap.toml` |
| `--test-jobs N` | run at most `N` tests at once, without limiting how many files compile at once, 1 to 999 |
| `--timeout N` | stop a test after `N` seconds (up to five digits), when it names no limit of its own |
| `--unlisted` | run nothing; list the test files that no target builds, and exit 1 if there are any |
| `-- arguments` | given to every test program chosen, after its `args` |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | every test passed |
| `1` | a test failed, or the build did |
| `2` | there are no tests, no test matches the words, or the command line is wrong |

Each test prints one line, `passed` or `FAILED`, and a failed test's output is shown under its line. A test the system
stops for lack of memory is run again on its own. The last line counts the tests that passed.

A file named like a test (`test_*.cpp`, `*_test.cpp`, `*_tests.cpp`) that lies beside a test but is in no target is
mentioned before the build. When a file that `git` does not track fails to compile, `pluss` says so.

A test target in `plussmap.toml` also takes:

| Key | Default | Meaning | When to set it |
|---|---|---|---|
| `timeout` | none | seconds after which the program is stopped; it counts as failed | a test that could hang |
| `expect-fail` | `false` | the test passes by failing; running out of time still fails it | something that must be refused |
| `serial` | `false` | the test runs by itself, after the others | tests that share a file or a port |

A test is a target with `type = "test"` in [`plussmap.toml`](cli-project-file.md), or, in a folder without one, a file
with a `main()` under `tests/`. Each test's output is kept apart and shown only if it fails. The command ends with exit
code 0 when every test passed. A test the system stops for lack of memory is run again on its own.

## Examples

### Example 1: tests found by the folder layout

The other files in `tests/` are helpers shared by the tests.

`lib/maths/maths/gcd.h`:

```cpp
#pragma once
int gcd(int a, int b);
```

`lib/maths/gcd.cpp`:

```cpp
#include <maths/gcd.h>
int gcd(int a, int b) { return b == 0 ? a : gcd(b, a % b); }
```

`tests/expect.h`:

```cpp
#pragma once
#include <iostream>
inline int expect(int got, int wanted) {
  if (got == wanted) return 0;
  std::cout << "got " << got << ", wanted " << wanted << '\n';
  return 1;
}
```

`tests/gcd_test.cpp`:

```cpp
#include "expect.h"
#include <maths/gcd.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto a = pluss::make_series({48.0, 17.0});
  const auto b = pluss::make_series({18.0, 5.0});
  const int first = gcd(a.items<double>()[0], b.items<double>()[0]);
  const int second = gcd(a.items<double>()[1], b.items<double>()[1]);
  return expect(first, 6) + expect(second, 1);
}
```

`tests/zero_test.cpp`:

```cpp
#include "expect.h"
#include <maths/gcd.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() { return expect(gcd(pluss::make_series({9.0, 4.0}).max().item<double>(), 0), 9); }
```

```bash
pluss test
```

```text
passed  zero_test
passed  gcd_test
2 of 2 tests passed
```

### Example 2: a failing test

What the failing program printed is shown under its name.

`src/shipping.h`:

```cpp
#pragma once
inline double shipping(double kilos) { return kilos > 10 ? 25.0 : 10.0; }
```

`src/main.cpp`:

```cpp
#include "shipping.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  for (const double kilos : pluss::make_series({3.0, 14.0}).items<double>())
    pluss::tils::println("{} kg: {}", kilos, shipping(kilos));
}
```

`tests/light_test.cpp`:

```cpp
#include "../src/shipping.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto light = pluss::make_series({1.0, 3.0, 9.0});
  const auto costs = pluss::tils::parfor(light, [](double kg) { return shipping(kg); });
  return (costs == 10.0).all().item<bool>() ? 0 : 1;
}
```

`tests/boundary_test.cpp`:

```cpp
#include "../src/shipping.h"
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const double kilos = pluss::make_series({4.0, 10.0}).max().item<double>();
  pluss::tils::println("{} kg costs {}, expected 25", kilos, shipping(kilos));
  return shipping(kilos) == 25.0 ? 0 : 1;
}
```

```bash
pluss test --jobs 1
```

```text
FAILED  boundary_test (exit code 1)
10 kg costs 10, expected 25
passed  light_test
1 of 2 tests passed
```

The command ends with exit code 1.

### Example 3: choosing tests

```bash
pluss test light
```

```text
passed  light_test
1 of 1 tests passed
```

```bash
pluss test nothing_like_this
```

```text
pluss test: no test matches
```

The command ends with exit code 2.

### Example 4: tests that need arguments and files

A test target says what to give the program and where to run it.

`plussmap.toml`:

```toml
[project]
name = "reader"

[target.reads_prices]
type = "test"
sources = ["reads_prices.cpp"]
deps = ["pluss"]
args = ["prices.txt", "3"]
cwd = "data"
```

`data/prices.txt`:

```text
4.5
2.0
9.9
```

`reads_prices.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <fstream>
#include <string>
#include <vector>

int main(int, char** argv) {
  std::ifstream file(argv[1]);
  std::vector<double> prices;
  for (double price; file >> price;) prices.push_back(price);
  const auto series = pluss::make_series(prices);
  pluss::tils::println("read {} prices, highest {}", series.numel(), series.max().item<double>());
  return series.numel() == std::stoi(argv[2]) ? 0 : 1;
}
```

```bash
pluss test
```

```text
passed  reads_prices
1 of 1 tests passed
```

### Example 5: time limits, a test that must fail, and tests run alone

`plussmap.toml`:

```toml
[project]
name = "limits"

[target.quick]
type = "test"
sources = ["quick.cpp"]

[target.stuck]
type = "test"
sources = ["stuck.cpp"]
timeout = 2

[target.refuses]
type = "test"
sources = ["refuses.cpp"]
expect-fail = true

[target.writes_first]
type = "test"
sources = ["report.cpp"]
serial = true

[target.writes_second]
type = "test"
sources = ["report.cpp"]
serial = true

[target.lagging]
type = "test"
sources = ["stuck.cpp"]
default = false
```

`quick.cpp`:

```cpp
int main() { return 0; }
```

`stuck.cpp`:

```cpp
#include <chrono>
#include <thread>

int main() { std::this_thread::sleep_for(std::chrono::seconds(60)); }
```

`refuses.cpp`:

```cpp
// A program that must refuse a negative size.
int main() {
  const int size = -1;
  return size < 0 ? 1 : 0;
}
```

`report.cpp`:

```cpp
// Both tests write the same file, so they must not run beside each other.
#include <cstdio>
#include <fstream>

int main() {
  if (std::ifstream("report.tmp")) return 1;
  std::ofstream("report.tmp") << "busy";
  std::remove("report.tmp");
}
```

```bash
pluss test --test-jobs 1
```

```text
passed  quick
FAILED  stuck (exit code 124)
stopped after 2 s
passed  refuses
passed  writes_first
passed  writes_second
4 of 5 tests passed
```

The command ends with exit code 1.

The two `writes` tests share a file and are marked `serial`; `lagging` is left out unless it is named.

```bash
pluss test quick refuses --test-jobs 1
```

```text
passed  quick
passed  refuses
2 of 2 tests passed
```

A test's own limit comes before `--timeout`:

```bash
pluss test stuck --timeout 30
```

```text
FAILED  stuck (exit code 124)
stopped after 2 s
0 of 1 tests passed
```

The command ends with exit code 1.

`--timeout` limits a test that names none:

```bash
pluss test lagging --timeout 3
```

```text
FAILED  lagging (exit code 124)
stopped after 3 s
0 of 1 tests passed
```

The command ends with exit code 1.

```bash
pluss test writes --test-jobs 0
```

```text
pluss test: --test-jobs needs a number from 1 to 999
```

The command ends with exit code 2.

### Example 6: a sanitizer profile

The test is expected to fail. With `--profile ubsan` the overflow stops the program, so it passes. The other two
profiles look for other mistakes, and a build without a profile looks for none.

`plussmap.toml`:

```toml
[project]
name = "overflow"

[target.total_overflows]
type = "test"
sources = ["main.cpp"]
expect-fail = true
```

`main.cpp`:

```cpp
#include <climits>

int main(int argc, char**) {
  int total = INT_MAX;
  total += argc;  // signed overflow: the undefined behaviour checker stops here
  return 0;
}
```

```bash
pluss test --profile ubsan
```

```text
passed  total_overflows
1 of 1 tests passed
```

```bash
pluss test
```

```text
FAILED  total_overflows (exit code 1)
it was expected to fail, and passed
0 of 1 tests passed
```

The command ends with exit code 1.

```bash
pluss test --profile asan
```

```text
FAILED  total_overflows (exit code 1)
it was expected to fail, and passed
0 of 1 tests passed
```

The command ends with exit code 1.

```bash
pluss test --profile tsan
```

```text
FAILED  total_overflows (exit code 1)
it was expected to fail, and passed
0 of 1 tests passed
```

The command ends with exit code 1.

## See also

[`pluss build`](cli-build.md) · [`plussmap.toml`](cli-project-file.md)

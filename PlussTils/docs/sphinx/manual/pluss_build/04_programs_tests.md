# 4. Several programs and tests

A project often has many small programs and tests that differ only by file. Writing a table for each would repeat itself.

## How it works

A `[programs.group]` table makes one target for every file that matches `each`. `name` says what to call each target:
`{file}` is the file's name without its ending. The group takes the same keys as a target. `type = "test"` makes each
one a test.

## The tools project

Three small programs read the same readings from a header. Three tests check the readings.

<!-- file: c4_tools/include/tools/readings.h -->
`include/tools/readings.h`:

```cpp
#pragma once

#include <pluss/pluss.h>

namespace tools {

// The readings every tool works on.
inline pluss::Series readings() { return pluss::make_series({4.0, 8.0, 15.0, 16.0, 23.0, 42.0}); }

}  // namespace tools
```
<!-- /file -->

<!-- file: c4_tools/tools/total.cpp -->
`tools/total.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

#include <tools/readings.h>

int main() { pluss::tils::println("total {}", tools::readings().sum().item<double>()); }
```
<!-- /file -->

<!-- file: c4_tools/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "tools"
deps = ["pluss"]

[all]
include = ["include"]

[programs.tools]
each = ["tools/*.cpp"]
name = "{file}"

[programs.tests]
each = ["tests/*.cpp"]
name = "{file}"
type = "test"
```
<!-- /file -->

`[all]` adds its settings to every target, so every file can include `<tools/readings.h>`. The two groups name their
targets after their files. Adding `tools/median.cpp` adds a program called `median`; the map does not change.

## Run one program

With more than one program, `pluss run` needs to know which one:

<!-- run: c4_tools | pluss run --target average -->
```bash
pluss run --target average
```

```text
average 18
```
<!-- /run -->

<!-- run: c4_tools | pluss run --target spread -->
```bash
pluss run --target spread
```

```text
spread 38
```
<!-- /run -->

Without `--target`, `pluss` lists the targets instead of guessing:

<!-- run: c4_tools | pluss run 2>&1 -->
```bash
pluss run 2>&1
```

```text
pluss run: several programs exist; choose one with --target:
  average
  spread
  total
```

The command ends with exit code 2.
<!-- /run -->

## Run several programs

`--target` takes every name that follows it, and a name may be written as the file of the program. These two mean the same:

<!-- run: c4_tools | pluss run --target average spread -->
```bash
pluss run --target average spread
```

```text
average 18
spread 38
```
<!-- /run -->

<!-- run: c4_tools | pluss run --target tools/average.cpp tools/spread.cpp -->
```bash
pluss run --target tools/average.cpp tools/spread.cpp
```

```text
average 18
spread 38
```
<!-- /run -->

The programs run one after the other, in the order you wrote them, and the run stops at the first that fails. `--parallel` runs
them at the same time; each program's output is kept whole and printed in the order you wrote them, under a line that says
which program it is and how it ended:

<!-- run: c4_tools | pluss run --target total average spread --parallel -->
```bash
pluss run --target total average spread --parallel
```

```text
== total (exit code 0)
total 108
== average (exit code 0)
average 18
== spread (exit code 0)
spread 38
```
<!-- /run -->

`pluss build` takes the same names, as plain words or after `--target`, and does everything `pluss run` does except run:
`pluss build average spread` compiles those two programs and what they need and stops.

Only programs can run. A library named in `--target` is refused, and in `pluss build` it is built.

## Run the tests

`pluss test` builds every test and runs them, several at once. The results are printed in the order of the project, each as soon as the ones before it are, so a run reads the same every time. (A `pluss` older than the release after 0.0.7 prints them as they finish, so the order can differ; `--jobs 1` fixes it.) A test passes when it exits with 0.

<!-- run: c4_tools | pluss test -->
```bash
pluss test
```

```text
FAILED  broken_test (exit code 1)
passed  count_test
passed  total_test
2 of 3 tests passed
```

The command ends with exit code 1.
<!-- /run -->

`broken_test` fails on purpose, so the run ends with a code other than 0. Name tests to run only those:

<!-- run: c4_tools | pluss test count_test total_test -->
```bash
pluss test count_test total_test
```

```text
passed  count_test
passed  total_test
2 of 2 tests passed
```
<!-- /run -->

## Programs and the code they share, in one folder

Most projects do not name their files after what they are. A folder holds `main.cpp` and `data_analysis.cpp`, which are
programs, and `stats.cpp`, which only implements a header. `mains = true` on a group sorts them by what is inside:
a file that defines `main()` is a program, and every other file the pattern matches is compiled once, as a library of
the group that each program links. Adding a program is adding a file with a `main()`; adding shared code is adding a file
without one.

<!-- file: c4_mixed/include/mix/stats.h -->
`include/mix/stats.h`:

```cpp
#pragma once

#include <pluss/pluss.h>

namespace mix {

// The mean of the readings, defined in src/stats.cpp.
double mean_reading();

}  // namespace mix
```
<!-- /file -->

<!-- file: c4_mixed/src/stats.cpp -->
`src/stats.cpp`:

```cpp
#include <mix/stats.h>

namespace mix {

double mean_reading() { return pluss::make_series({2.0, 4.0, 9.0}).mean().item<double>(); }

}  // namespace mix
```
<!-- /file -->

<!-- file: c4_mixed/src/main.cpp -->
`src/main.cpp`:

```cpp
#include <pluss/tils.h>

#include <mix/stats.h>

int main() { pluss::tils::println("main: mean {}", mix::mean_reading()); }
```
<!-- /file -->

<!-- file: c4_mixed/src/data_analysis.cpp -->
`src/data_analysis.cpp`:

```cpp
#include <pluss/tils.h>

#include <mix/stats.h>

int main() { pluss::tils::println("data_analysis: twice the mean {}", 2 * mix::mean_reading()); }
```
<!-- /file -->

<!-- file: c4_mixed/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "mix"
deps = ["pluss"]

[all]
include = ["include"]

[programs.apps]
each = ["src/*.cpp"]     # every .cpp in src/ ...
mains = true             # ... but only the files that define main() are programs
```
<!-- /file -->

`stats.cpp` has no `main()`, so it is not a program; the other two are, named after their files. Each is chosen with
`--target`, and `pluss run` followed by the file's name finds it too (it says on the error stream which file it found):

<!-- run: c4_mixed | pluss run --target data_analysis -->
```bash
pluss run --target data_analysis
```

```text
data_analysis: twice the mean 10
```
<!-- /run -->

<!-- run: c4_mixed | pluss run main.cpp -->
```bash
pluss run main.cpp
```

```text
main: mean 5
```
<!-- /run -->

The shared library is a target called `apps_shared`, after the group. Without `mains = true`, every file `each` matches is a
program, and a file without a `main()` fails to link.

## Leave a group out of a plain build

`default = false` on a target or a group leaves it out of a bare `pluss build` and `pluss test`; it is built when it is
named. Chapter 7 uses this for programs that are only needed now and then.

## Where next

[Chapter 5](05_libraries.md) moves shared code into libraries.

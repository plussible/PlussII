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

## Leave a group out of a plain build

`default = false` on a target or a group leaves it out of a bare `pluss build` and `pluss test`; it is built when it is
named. Chapter 7 uses this for programs that are only needed now and then.

## Where next

[Chapter 5](05_libraries.md) moves shared code into libraries.

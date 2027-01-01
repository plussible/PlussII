# 3. Your first plussmap.toml

A `plussmap.toml` names what to build. Everything else is found by `pluss`.

## How it works

The file is made of tables. `[project]` describes the project; each `[target.name]` is one thing to build: a program, a
library or a test. A target says which files it is made of (`sources`) and what it uses (`deps`). `pluss` finds the
file in the folder you run it in, or in a folder above.

| Key | Meaning |
| --- | --- |
| `[project]` `name` | the name of the project |
| `[project]` `deps` | what every target uses; `"pluss"` is PlussII |
| `[target.name]` `type` | `executable` (the default), `static`, `shared` or `test` |
| `[target.name]` `sources` | files, or patterns: `*` stays inside a folder, `**` goes through folders |
| `[target.name]` `deps` | other targets, dependencies, and `pluss` |
| `[target.name]` `include`, `define`, `flags`, `link` | what the compiler and the linker are given |

## One program

`notes` has a main file and a second file that does part of the work. Both are named in `sources`, and the target uses
PlussII.

<!-- file: c3_notes/notes.cpp -->
`notes.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

#include "tally.h"

int main() {
  const auto hours = pluss::make_series({2.0, 3.5, 1.0, 4.5});
  pluss::tils::println("{} entries, {} hours", hours.numel(), total_hours(hours));
}
```
<!-- /file -->

<!-- file: c3_notes/tally.h -->
`tally.h`:

```cpp
#pragma once

#include <pluss/pluss.h>

// The sum of a Series of hours.
double total_hours(const pluss::Series& hours);
```
<!-- /file -->

<!-- file: c3_notes/tally.cpp -->
`tally.cpp`:

```cpp
#include "tally.h"

double total_hours(const pluss::Series& hours) { return hours.sum().item<double>(); }
```
<!-- /file -->

<!-- file: c3_notes/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "notes"

[target.notes]
sources = ["notes.cpp", "tally.cpp"]
deps = ["pluss"]
```
<!-- /file -->

<!-- run: c3_notes | pluss run -->
```bash
pluss run --project
```

```text
4 entries, 11 hours
```
<!-- /run -->

`pluss run` builds only what changed since the last run, so a second run compiles nothing:

<!-- run: c3_notes | pluss run --target notes -->
```bash
pluss run --target notes
```

```text
4 entries, 11 hours
```
<!-- /run -->

`--target` names the program to run. It is needed only when a project has more than one program (chapter 4).

## Patterns instead of names

Naming every file does not scale. A pattern in `sources` takes every file that matches, and new files are picked up
without editing the map. `"*.cpp"` takes every `.cpp` beside the map; `"src/**/*.cpp"` takes every `.cpp` below `src`.

## Where next

[Chapter 4](04_programs_tests.md) builds several programs from one map.

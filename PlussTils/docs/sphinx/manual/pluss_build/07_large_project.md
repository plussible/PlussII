# 7. A large project

A large project is the earlier chapters together: a shared library, programs in folders, tests, a third-party library that
may be missing, a generated header, and a way of building of your own.

## The bank project

<!-- file: c7_bank/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "bank"
deps = ["pluss"]

[all]
include = ["include"]

# A third-party library the audits may use: left out when the machine does not have it.
[dependency.turbo]
prefix = "${env:TURBO_HOME:-vendor/turbo}"
optional = true

# A header filled in before anything is compiled.
[generate.version]
template = "version.h.in"
output = "bank/version.h"
values = { NAME = "bank", VERSION = "2.1" }

# The code every program shares.
[target.bank_io]
type = "static"
sources = ["src/io/*.cpp"]
public-include = ["include"]

# One program for every file in a folder.
[programs.eda]
each = ["src/eda/*.cpp"]
name = "{file}"
deps = ["bank_io"]
needs = ["version"]

[programs.tables]
each = ["src/tables/*.cpp"]
name = "{file}"
deps = ["bank_io"]
default = false

[programs.audit]
each = ["src/audit/*.cpp"]
name = "{file}"
deps = ["bank_io", "turbo"]
default = false

[programs.tests]
each = ["tests/*.cpp"]
name = "{file}"
type = "test"
deps = ["bank_io"]

# A way of building of your own, chosen with --profile.
[profile.checked]
define = ["BANK_CHECKED=1"]
flags = ["-O0", "-g"]
```
<!-- /file -->

The folders hold what their names say:

| Folder | Holds |
| --- | --- |
| `include/bank/` | `data.h`, the header every part includes |
| `src/io/` | `data.cpp`, the shared code: the library `bank_io` |
| `src/eda/` | one program per file: `loan_eda`, `customer_eda` |
| `src/tables/` | `risk_table`, built only when asked for |
| `src/audit/` | `audits`, built only when asked for, and the only part that may use `turbo` |
| `tests/` | one test per file |

<!-- file: c7_bank/include/bank/data.h -->
`include/bank/data.h`:

```cpp
#pragma once

#include <pluss/pluss.h>

namespace bank {

// The balances of every account, in whole currency units.
pluss::Series balances();

// The size of every loan, in whole currency units.
pluss::Series loans();

}  // namespace bank
```
<!-- /file -->

<!-- file: c7_bank/src/io/data.cpp -->
`src/io/data.cpp`:

```cpp
#include <bank/data.h>

namespace bank {

pluss::Series balances() { return pluss::make_series({1200.0, 87.5, 15000.0, 430.0, 9800.0, 52.0}); }

pluss::Series loans() { return pluss::make_series({5000.0, 12000.0, 800.0, 25000.0}); }

}  // namespace bank
```
<!-- /file -->

<!-- file: c7_bank/src/eda/loan_eda.cpp -->
`src/eda/loan_eda.cpp`:

```cpp
#include <bank/data.h>
#include <bank/version.h>
#include <pluss/tils.h>

int main() {
  const auto loans = bank::loans();
  pluss::tils::println("{} {}: {} loans, largest {}, mean {}", BANK_NAME, BANK_VERSION, loans.numel(), loans.max().item<double>(),
                       loans.mean().item<double>());
}
```
<!-- /file -->

## Reading the map

- **`[all]`** puts `include/` on the include path of every target, so every file can include `<bank/data.h>`.
- **`[dependency.turbo]`** is the optional third-party library of chapter 6. The folder comes from `TURBO_HOME` and falls
  back to `vendor/turbo`.
- **`[generate.version]`** fills `version.h.in` in with the values given and writes `bank/version.h` before anything that
  `needs` it is compiled. The file is rewritten only when its contents change. The two `eda` programs list
  `needs = ["version"]`, so they can include `<bank/version.h>` and print the name and version.
- **`[target.bank_io]`** is the library. `public-include` lets every program that uses it find its header.
- **`[programs.eda]`**, **`[programs.tables]`**, **`[programs.audit]`** are one program for every file in their folder, named
  after the file. `tables` and `audit` set `default = false`.
- **`[programs.tests]`** makes a test for every file in `tests/`.
- **`[profile.checked]`** is a way of building of your own: its `define` and `flags` are added when you ask for it with
  `--profile checked`.

## Build and run

A bare `pluss build` builds the library, the two `eda` programs and the tests, because the other groups are left out of a
plain build. Run a program by its name:

<!-- run: c7_bank | pluss run --target loan_eda -->
```bash
pluss run --target loan_eda
```

```text
bank 2.1: 4 loans, largest 25000, mean 10700
```
<!-- /run -->

<!-- run: c7_bank | pluss run --target customer_eda -->
```bash
pluss run --target customer_eda
```

```text
bank 2.1: 6 accounts, smallest 52, total 26569.5
```
<!-- /run -->

A program that is not built by default is built when you name it:

<!-- run: c7_bank | pluss run --target risk_table -->
```bash
pluss run --target risk_table
```

```text
loans are 1.61 times the balances
```
<!-- /run -->

The audits do not use `turbo` on this machine, so its code is left out:

<!-- run: c7_bank | pluss run --target audits -->
```bash
pluss run --target audits
```

```text
6 accounts audited
```
<!-- /run -->

Point `TURBO_HOME` at a folder that exists and the same program takes the other path:

<!-- run: c7_bank | TURBO_HOME=alt_turbo pluss run --target audits -->
```bash
TURBO_HOME=alt_turbo pluss run --target audits
```

```text
6 accounts audited
turbo is on
```
<!-- /run -->

## Your own way of building

`--profile checked` builds with the settings of `[profile.checked]`. The program sees `BANK_CHECKED` and says so. The default
build is untouched, and the two builds are kept apart, so switching back compiles nothing again.

<!-- run: c7_bank | pluss run --target audits --profile checked -->
```bash
pluss run --target audits --profile checked
```

```text
checked build: 6 accounts audited
```
<!-- /run -->

<!-- run: c7_bank | pluss run --target audits -->
```bash
pluss run --target audits
```

```text
6 accounts audited
```
<!-- /run -->

## Tests

<!-- run: c7_bank | pluss test -->
```bash
pluss test
```

```text
passed  data_test
1 of 1 tests passed
```
<!-- /run -->

## Growing the project

- **A new program in a folder:** add the file. Nothing in the map changes.
- **A new folder of programs:** add a `[programs.name]` table.
- **A new library:** add a `[target.name]` with `type = "static"`, then list it in `deps`.
- **A new third-party library:** add a `[dependency.name]`, then list it in `deps`.
- **A new test:** add the file to `tests/`.

## Where next

[Chapter 8](08_installed_libraries.md) names libraries by the folder they are installed in. [Chapter 9](09_many_folders.md) gives each folder its own `plussmap.toml`, [chapter 10](10_editor.md) sets up your editor, [chapter 11](11_from_cmake.md) moves a CMake project over, and [chapter 12](12_decisions_pitfalls.md) helps you choose between the forms and reads the messages for a map that is wrong.

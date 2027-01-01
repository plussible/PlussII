# pluss init

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

A folder laid out as below builds with no build file at all. `pluss init` writes out the `plussmap.toml` that the layout
stands for, so you can start changing it.

## Usage

```text
pluss init [folder]
```

| Folder | What `pluss` takes it to be |
|---|---|
| `src/` | the program: each file with a `main()` is a program, the others are shared |
| `lib/<name>/` | a library called `<name>` |
| `include/` | headers every part can include |
| `tests/` | each file with a `main()` is a test, the others are helpers |

It does not overwrite: a folder that already has a `plussmap.toml` is left alone.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | `plussmap.toml` was written |
| `1` | there is already a `plussmap.toml`, or there are no sources in `src/` or `lib/` |
| `2` | more than one folder was given |

## Examples

### Example 1: a program and a library

`lib/text/text/shout.h`:

```cpp
#pragma once
#include <string>
std::string shout(std::string words);
```

`lib/text/shout.cpp`:

```cpp
#include <text/shout.h>
#include <cctype>
std::string shout(std::string words) {
  for (char& c : words) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return words + "!";
}
```

`src/main.cpp`:

```cpp
#include <text/shout.h>
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto words = pluss::make_note({"ready", "steady", "go"});
  for (std::int64_t i = 0; i < words.numel(); ++i)
    pluss::tils::println("{}", shout(std::string(words.at(i))));
}
```

```bash
pluss init
```

```text
Wrote ~/init1/plussmap.toml
```

```bash
cat plussmap.toml
```

```text
[project]
name = "init1"

[all]
include = ["src", "lib", "lib/text"]

[target.text]
type = "static"
sources = ["lib/text/**/*.cpp"]
deps = ["pluss"]

[target.init1]
sources = ["src/**/*.cpp"]
deps = ["text", "pluss"]
```

```bash
pluss run --project
```

```text
READY!
STEADY!
GO!
```

### Example 2: several programs and a test

`src/import.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

int main() {
  pluss::table::DataFrame({{"sku", pluss::make_note({"A1", "B2"})},
                           {"units", pluss::make_series({4.0, 9.0})}}).save_csv("stock.csv");
  std::cout << "imported 2 rows\n";
}
```

`src/export.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>
#include <iostream>

int main() {
  const pluss::table::DataFrame stock({{"sku", pluss::make_note({"A1", "B2"})},
                                       {"units", pluss::make_series({4.0, 9.0})}});
  std::cout << "exporting\n";
  stock.show(std::cout);
}
```

`tests/smoke_test.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() { return pluss::make_series({4.0, 9.0}).sum().item<double>() == 13.0 ? 0 : 1; }
```

```bash
pluss init
```

```text
Wrote ~/init2/plussmap.toml
```

```bash
cat plussmap.toml
```

```text
[project]
name = "init2"

[all]
include = ["src", "tests"]

[target.export]
sources = ["src/export.cpp"]
deps = ["pluss"]

[target.import]
sources = ["src/import.cpp"]
deps = ["pluss"]

[target.smoke_test]
type = "test"
sources = ["tests/smoke_test.cpp"]
deps = ["pluss"]
```

```bash
pluss run --target export
```

```text
exporting
==================
     | sku   units
------------------
0    | A1    4
1    | B2    9
------------------
[2 cs x 2 feat]
```

### Example 3: naming a folder, and what is refused

`tool/src/main.cpp`:

```cpp
int main() {}
```

`notes/readme.txt`:

```text
no code here
```

```bash
pluss init tool
```

```text
Wrote ~/init3/tool/plussmap.toml
```

```bash
pluss init tool
```

```text
pluss init: ~/init3/tool/plussmap.toml is already there
```

The command ends with exit code 1.

```bash
pluss init notes
```

```text
pluss init: ~/init3/notes has no source files in src/ or lib/
```

The command ends with exit code 1.

## See also

[`pluss new`](cli-new.md) · [`plussmap.toml`](cli-project-file.md)

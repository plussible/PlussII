# pluss init

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

A folder laid out as below builds with no build file at all. `pluss init` writes out the `pluss.toml` that the layout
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

It does not overwrite: a folder that already has a `pluss.toml` is left alone.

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
#include <iostream>
int main() { std::cout << shout("ready") << '\n'; }
```

```bash
pluss init
```

```text
Wrote ~/init1/pluss.toml
```

```bash
cat pluss.toml
```

```text
[project]
name = "init1"

[all]
include = ["src", "lib", "lib/text"]

[target.text]
type = "static"
sources = ["lib/text/**/*.cpp"]
deps = []

[target.init1]
sources = ["src/**/*.cpp"]
deps = ["text"]
```

```bash
pluss run
```

```text
[  1/4] compile text: lib/text/shout.cpp
[  2/4] library text
[  3/4] compile init1: src/main.cpp
[  4/4] link init1
pluss: built 4 steps (0 already up to date)
READY!
```

### Example 2: several programs and a test

`src/import.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "importing\n"; }
```

`src/export.cpp`:

```cpp
#include <iostream>
int main() { std::cout << "exporting\n"; }
```

`tests/smoke_test.cpp`:

```cpp
int main() { return 0; }
```

```bash
pluss init
```

```text
Wrote ~/init2/pluss.toml
```

```bash
cat pluss.toml
```

```text
[project]
name = "init2"

[all]
include = ["src", "tests"]

[target.export]
sources = ["src/export.cpp"]
deps = []

[target.import]
sources = ["src/import.cpp"]
deps = []

[target.smoke_test]
type = "test"
sources = ["tests/smoke_test.cpp"]
deps = []
```

```bash
pluss run --target export
```

```text
[  1/2] compile export: src/export.cpp
[  2/2] link export
pluss: built 2 steps (0 already up to date)
exporting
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
Wrote ~/init3/tool/pluss.toml
```

```bash
pluss init tool
```

```text
pluss init: ~/init3/tool/pluss.toml is already there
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

[`pluss new`](cli-new.md) · [`pluss.toml`](cli-project-file.md)

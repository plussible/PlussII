# Feature checks

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

A `[check.name]` asks whether this machine has something, by compiling a little code. The answer is an
[option](cli-project-file.md) of the same name: `[target.x.name]` applies when the code compiled, `[target.x.no-name]`
when it did not. Use it when a project should work with and without a header or a library.

## Keys

| Key | Meaning | When to use it |
|---|---|---|
| `header` | a header, or a list of them, that must be found | asking for a header |
| `code` | C++ that must compile, after the headers | asking about the language, the machine or a declaration |
| `link` | what to link with; the code must then also link | asking for a library |
| `include` | folders to search | headers in a place of their own |
| `flags` | words for the compiler | a standard or a switch the code needs |

A check needs `header` or `code`. It is tried on every build. `--with name` and `--without name` decide by hand, and no
code is tried for that one.

## Examples

### Example 1: a header that is there and one that is not

`plussmap.toml`:

```toml
[project]
name = "probe"

[check.optional]
header = "optional"

[check.turbo]
header = "turbo_engine.h"

[target.probe]
sources = ["main.cpp"]

[target.probe.optional]
define = ["HAS_OPTIONAL=1"]

[target.probe.turbo]
define = ["HAS_TURBO=1"]

[target.probe.no-turbo]
define = ["HAS_TURBO=0"]
```

`main.cpp`:

```cpp
#include <iostream>

#ifndef HAS_OPTIONAL
#define HAS_OPTIONAL 0
#endif

int main() { std::cout << "optional " << HAS_OPTIONAL << ", turbo " << HAS_TURBO << std::endl; }
```

```bash
pluss run --project
```

```text
optional 1, turbo 0
```

### Example 2: deciding by hand

```bash
pluss run --project --with turbo
```

```text
optional 1, turbo 1
```

```bash
pluss run --project --without optional
```

```text
optional 0, turbo 0
```

### Example 3: code, flags and a library

`plussmap.toml`:

```toml
[project]
name = "probecode"

[check.wide]
code = "static_assert(sizeof(long) == 8);"
flags = ["-std=c++20"]

[check.mathlib]
header = ["cmath"]
code = "int main() { return static_cast<int>(std::sqrt(0.0)); }"
link = ["-lm"]

[target.probecode]
sources = ["main.cpp"]

[target.probecode.wide]
define = ["WIDE=1"]

[target.probecode.no-wide]
define = ["WIDE=0"]

[target.probecode.mathlib]
define = ["MATHLIB=1"]
link = ["-lm"]

[target.probecode.no-mathlib]
define = ["MATHLIB=0"]
```

`main.cpp`:

```cpp
#include <iostream>

int main() { std::cout << "64-bit long " << WIDE << ", maths library " << MATHLIB << std::endl; }
```

```bash
pluss run --project
```

```text
64-bit long 1, maths library 1
```

### Example 4: a check with nothing to try

`plussmap.toml`:

```toml
[project]
name = "probebad"

[check.empty]
flags = ["-O1"]

[target.probebad]
sources = ["main.cpp"]
```

```bash
pluss build --project
```

```text
pluss: plussmap.toml:4: [check.empty] needs 'header' or 'code'
```

The command ends with exit code 2.

## See also

[`plussmap.toml`](cli-project-file.md) · [Other machines](cli-platforms.md)

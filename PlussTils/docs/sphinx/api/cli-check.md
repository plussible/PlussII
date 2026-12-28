# pluss check

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss check` compiles and links a program and does not run it. It lists the errors, one per line, or as data for an
editor or an assistant that reads them.

## Usage

```text
pluss check file.cpp [more.cpp ...] [options]
pluss check - [options]
```

Each file is checked on its own, as [`pluss run`](cli-run.md) would build it: the `.cpp` beside each local header it
includes is built with it. Files end in `.cpp`, `.cc`, `.cxx` or `.pls`.

| Option | Meaning |
|---|---|
| `-` | read the program from standard input |
| `--json` | answer as JSON, for editors and other tools |
| `--release`, `--debug` | the build type (default: optimised, keeping readable stack traces) |
| `--jobs N` | how many files to compile at once, 1 to 256 |
| `--compiler path` | the C++ compiler to build with: a name on the path, or the path to it. The same as `CXX` for this command; it wins over `CXX` and over `compiler` in `plussmap.toml` |
| `--clean` | discard the cached build first |
| `--verbose` | show the build |

**Output.** A program that builds prints `ok: file.cpp compiles and links ...`. Otherwise there is one line per problem,
`file:line:column: severity: message`.

With `--json` each file gives an object holding `file`, `ok`, `stage` and `diagnostics`; each diagnostic has `file`,
`line`, `column`, `severity` and `message`. `advice` is added for a missing or a second `main()`, and `output` when no
diagnostic could be read. Several files give a list.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | everything builds |
| `1` | something does not build |
| `2` | the command line is wrong |

If this PlussII download links libraries installed in another prefix, set `CMAKE_PREFIX_PATH` to that prefix before
running `pluss check`. The native builder reads the installed libraries' exported target records and links their
libraries directly; it does not invoke CMake. For example, a download with Arrow and Parquet supplied by a Conda
environment can be checked with:

```bash
CMAKE_PREFIX_PATH="$CONDA_PREFIX" pluss check program.cpp
```

The variable names the location of installed dependency records, even when `pluss` builds with its own engine.

## Examples

### Example 1: a program that builds

`good.cpp`:

```cpp
#include <pluss/pluss.h>
int main() { return pluss::make_series({1.0}).numel() == 1 ? 0 : 1; }
```

```bash
pluss check good.cpp
```

```text
ok: good.cpp compiles and links against PlussII 0.0.7
```

### Example 2: a program with mistakes

All the errors are listed, with their lines and columns. Nothing is run.

`bad.cpp`:

```cpp
#include <pluss/pluss.h>

int main() {
  const auto s = pluss::make_series({1.0, 2.0});
  const auto t = s.no_such_method();
  return undefined_name;
}
```

```bash
pluss check bad.cpp
```

```text
~/check2/bad.cpp:5:20: error: no member named 'no_such_method' in 'pluss::codem::Series'
~/check2/bad.cpp:6:10: error: use of undeclared identifier 'undefined_name'
pluss check: the build failed (bad.cpp)
```

The command ends with exit code 1.

The same, as data:

```bash
pluss check bad.cpp --json
```

```text
{"file": "~/check2/bad.cpp", "ok": false, "stage": "build", "diagnostics": [{"file": "~/check2/bad.cpp", "line": 5, "column": 20, "severity": "error", "message": "no member named 'no_such_method' in 'pluss::codem::Series'"}, {"file": "~/check2/bad.cpp", "line": 6, "column": 10, "severity": "error", "message": "use of undeclared identifier 'undefined_name'"}]}
```

The command ends with exit code 1.

### Example 3: code from standard input

This checks a piece of code that is not in a file yet.

```bash
printf 'int main() { int x = "ten"; return x; }\n' | pluss check -
```

```text
~/.cache/pluss/check/snippet.cpp:1:18: error: cannot initialize a variable of type 'int' with an lvalue of type 'const char[4]'
pluss check: the build failed (snippet.cpp)
```

The command ends with exit code 1.

```bash
printf 'int main() { return 0; }\n' | pluss check -
```

```text
ok: snippet.cpp compiles and links against PlussII 0.0.7
```

### Example 4: several programs, and a missing definition

Each file is checked on its own. A function that is declared and never defined is found at the link step.

`fine.cpp`:

```cpp
int main() { return 0; }
```

`unlinked.cpp`:

```cpp
void promised();
int main() { promised(); }
```

```bash
pluss check fine.cpp unlinked.cpp
```

```text
ok: fine.cpp compiles and links against PlussII 0.0.7
error: undefined symbol: promised()
pluss check: the build failed (unlinked.cpp)
```

The command ends with exit code 1.

## See also

[`pluss run`](cli-run.md) · [`pluss doctor`](cli-doctor.md)

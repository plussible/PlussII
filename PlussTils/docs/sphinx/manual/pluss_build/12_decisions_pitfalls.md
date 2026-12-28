# 12. Decisions and pitfalls

## Decisions

| You have | Use |
| --- | --- |
| one file | `pluss run file.cpp` |
| a few files and no map | the folder layout: `src/`, `lib/`, `include/`, `tests/` |
| a layout that needs a third-party library, a generated file or your own settings | `pluss init`, then edit `plussmap.toml` |
| many programs that differ by file | a `[programs.group]` |
| code shared by programs | a `[target.name]` with `type = "static"` |
| a library installed on the machine | `[dependency.name]` with `prefix` and `libs` |
| a library that may be missing | the same, with `optional = true` |
| source kept beside the project | `[dependency.name]` with `path` |
| a file made before compiling | `[generate.name]` |
| a build with other settings | `[profile.name]`, chosen with `--profile` |

## Pitfalls

When a map is wrong, `pluss` names the line or the target and builds nothing.

### A key with a typo

`souces` is not a key. `pluss` names the line and lists the keys a target takes.

<!-- file: c12_typo/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "typo"
deps = ["pluss"]

[target.app]
souces = ["main.cpp"]
```
<!-- /file -->

<!-- run: c12_typo | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: plussmap.toml:6: unknown key 'souces' in [target.app] (it takes: args, cuda-flags, cwd, default, define, deps, exclude, expect-fail, flags, include, link, linux, macos, needs, objcxx-flags, option, pch, proto, public-define, public-flags, public-include, public-link, serial, sources, standard, timeout, type, windows; a newer pluss may know it: pluss update)
```

The command ends with exit code 2.
<!-- /run -->

### A file that is not there

<!-- file: c12_nosource/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "nosource"
deps = ["pluss"]

[target.app]
sources = ["main.cpp", "helpers.cpp"]
```
<!-- /file -->

<!-- run: c12_nosource | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: target 'app': there is no file ./helpers.cpp
```

The command ends with exit code 2.
<!-- /run -->

### Two targets that need each other

<!-- file: c12_cycle/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "cycle"
deps = ["pluss"]

[target.first]
type = "static"
sources = ["main.cpp"]
deps = ["second"]

[target.second]
type = "static"
sources = ["main.cpp"]
deps = ["first"]
```
<!-- /file -->

<!-- run: c12_cycle | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: plussmap.toml:5: targets depend on one another in a circle: first -> second -> first
```

The command ends with exit code 2.
<!-- /run -->

### A header the project does not provide

The map is right, but the program includes a header that exists nowhere in the project. The compiler's message is shown,
then `pluss` says which step failed.

<!-- file: c12_noheader/main.cpp -->
`main.cpp`:

```cpp
#include <pluss/pluss.h>
#include <pricing/price.h>

int main() {}
```
<!-- /file -->

<!-- run: c12_noheader | pluss build 2>&1 | grep -E "error:|failed" -->
```bash
pluss build 2>&1 | grep -E "error:|failed"
```

```text
./main.cpp:2:10: fatal error: 'pricing/price.h' file not found
pluss: failed: compile app: main.cpp
pluss: the build failed (1 step failed)
```
<!-- /run -->

### A library that is not installed

Chapter 6 shows the message for a dependency whose folder is missing and not optional. Mark it `optional = true`, or set the
variable its `prefix` reads.

## Where to look when something is wrong

- `pluss doctor` checks that this machine can build at all, and says what is missing.
- `pluss chronicle` explains the last failure and where to begin.
- `pluss help plussmap.toml` lists every key, and the [project file reference](../../api/cli-project-file.md) shows each with
  examples.

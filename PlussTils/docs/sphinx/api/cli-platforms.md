# Other machines

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

A `[platform.name]` says what builds for another machine, such as a board. `--platform name` chooses it for
`pluss run`, `pluss build` and `pluss test`. What is built for each platform is kept apart.

## Keys

| Key | Meaning |
|---|---|
| `system` | `"linux"` or `"macos"`: which `[x.linux]` or `[x.macos]` tables apply |
| `compiler`, `c-compiler`, `archiver` | the tools to use; without `compiler`, the usual one |
| `target` | the machine's name, for a compiler that builds for several |
| `sysroot` | the folder holding that machine's headers and libraries |
| `flags`, `link` | added to every compile and every link |
| `runner` | the words put before a built program by `pluss run` and `pluss test`, such as an emulator |

A target that depends on `pluss` cannot be built for a platform: that download is for the machine you are on.

## Examples

### Example 1: flags and a runner

This platform builds on the same system, with a definition of its own, and runs the program through `env`. The plain
run shows the difference. The file also names a second platform that uses another compiler.

`plussmap.toml`:

```toml
[project]
name = "board"

[platform.bench]
system = "macos"
flags = ["-DBOARD=1"]
runner = ["/usr/bin/env", "PROBE=attached"]

[platform.pi]
system = "linux"
compiler = "aarch64-linux-gnu-g++"
c-compiler = "aarch64-linux-gnu-gcc"

[target.board]
sources = ["main.cpp"]
```

`main.cpp`:

```cpp
#include <cstdlib>
#include <iostream>

#ifndef BOARD
#define BOARD 0
#endif

int main() {
  const char* probe = std::getenv("PROBE");
  std::cout << "board " << BOARD << ", probe " << (probe ? probe : "none") << std::endl;
}
```

```bash
pluss run --project
```

```text
board 0, probe none
```

```bash
pluss run --project --platform bench
```

```text
board 1, probe attached
```

### Example 2: a compiler this machine does not have

```bash
pluss build --project --platform pi
```

```text
pluss: the compiler aarch64-linux-gnu-g++ does not run
```

The command ends with exit code 1.

### Example 3: a platform that is not there

```bash
pluss build --project --platform nowhere
```

```text
pluss build: there is no [platform.nowhere]
```

The command ends with exit code 2.

### Example 4: a system that is not supported

`plussmap.toml`:

```toml
[project]
name = "boardbad"

[platform.desk]
system = "windows"

[target.boardbad]
sources = ["main.cpp"]
```

```bash
pluss build --project --platform desk
```

```text
pluss: plussmap.toml:4: [platform.desk]: 'system' is "linux" or "macos"
```

The command ends with exit code 2.

### Example 5: PlussII on a platform

`plussmap.toml`:

```toml
[project]
name = "boardsdk"

[platform.bench]
system = "macos"

[target.boardsdk]
sources = ["main.cpp"]
deps = ["pluss"]
```

```bash
pluss build --project --platform bench
```

```text
pluss: "pluss" is the PlussII download for this machine; it cannot be used with --platform
```

The command ends with exit code 2.

## See also

[`plussmap.toml`](cli-project-file.md) · [`pluss run`](cli-run.md) · [`pluss test`](cli-test.md)

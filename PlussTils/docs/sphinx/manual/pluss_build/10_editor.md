# 10. Your editor

An editor that underlines errors and completes names has to compile your files the way the build does: with the same
include folders, the same defines, the same language standard. `pluss` writes that down for it.

## How it works

Every `pluss build`, `pluss run` and `pluss test` of a project writes `plussmap.commands.json` beside `plussmap.toml`. It
lists each source file with the compiler and the words it was given. The file is rewritten only when it changes, so an editor
watching it is not disturbed by builds that change nothing. A folder you cannot write to is left alone.

The same list is also kept in the build folder as `compile_commands.json`, the name some tools look for.

`plussmap.commands.json` holds this machine's paths, so keep it out of version control. `pluss new` writes a `.gitignore` that
does.

## VS Code

VS Code's C/C++ extension reads the list when `compileCommands` says where it is. `pluss new` writes this file for you:

<!-- file: c10_editor/.vscode/c_cpp_properties.json -->
`.vscode/c_cpp_properties.json`:

```json
{
  "version": 4,
  "configurations": [
    {
      "name": "pluss",
      "compileCommands": "${workspaceFolder}/plussmap.commands.json",
      "cppStandard": "c++20"
    }
  ]
}
```
<!-- /file -->

For a project you already have, make the same file. From then on, include paths and defines come from your
`plussmap.toml`: nothing is repeated in the editor's settings, and a change to `[all]` or to a dependency reaches the
editor with the next build.

## The editor project

<!-- file: c10_editor/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "editor"

[all]
define = ["UNITS=\"metric\""]
include = ["include"]

[target.editor]
sources = ["src/main.cpp", "src/helper.cpp"]
```
<!-- /file -->

<!-- file: c10_editor/src/main.cpp -->
`src/main.cpp`:

```cpp
#include <editor/helper.h>

#include <iostream>

int main() { std::cout << units() << "\n"; }
```
<!-- /file -->

Build it, and the list appears beside `plussmap.toml`:

<!-- run: c10_editor | pluss run -->
```bash
pluss run --project
```

```text
metric
```
<!-- /run -->

<!-- run: c10_editor | ls plussmap.commands.json -->
```bash
ls plussmap.commands.json
```

```text
plussmap.commands.json
```
<!-- /run -->

It has one entry for each source file the build compiles:

<!-- run: c10_editor | grep -c '"file"' plussmap.commands.json -->
```bash
grep -c '"file"' plussmap.commands.json
```

```text
2
```
<!-- /run -->

and each entry holds `UNITS="metric"` and the include folder of the project among the words the compiler was given, which is
what the editor reads.

<!-- run: c10_editor | grep -c 'UNITS=' plussmap.commands.json -->
```bash
grep -c 'UNITS=' plussmap.commands.json
```

```text
2
```
<!-- /run -->

## Other editors

An editor or tool that reads a JSON compilation database takes `plussmap.commands.json` or the `compile_commands.json` in the
build folder (`--build-dir` says where that is; by default it is in `pluss`'s cache folder). A tool that finds the file only by
that exact name in the project's folder, such as a language server, is pointed at the folder of the build with its own
setting (for clangd, `--compile-commands-dir`).

## Decisions

| You use | Do |
| --- | --- |
| VS Code | keep `compileCommands` as above |
| a language server that wants `compile_commands.json` | point it at the build folder: `pluss build --build-dir build`, then give it `build/` |
| nothing special | nothing: the list is written anyway |

## Pitfalls

- **An editor still shows an include error after you add a dependency.** The list is written by a build. Run `pluss build`
  once, and the editor picks it up.
- **A new source file the editor does not know.** A file is in the list when a target compiles it. A file no target lists gets
  no entry; add it to a target, or let `[programs.x]` find it.
- **`plussmap.commands.json` in a commit.** It holds your machine's paths. Add it to `.gitignore`.

## Where next

[Chapter 11](11_from_cmake.md) takes a project that builds with CMake and moves it to `pluss`.

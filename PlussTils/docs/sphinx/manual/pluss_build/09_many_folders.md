# 9. A project in many folders

A large project is easier to read when each folder says for itself what it builds. A library's folder holds its sources, its
headers and a `plussmap.toml` that lists its targets, with every path written from that folder. The project's own file lists
the folders to join.

## How it works

In the project's `plussmap.toml`, `include` under `[project]` names the folders:

```toml
[project]
name = "folders"
include = ["libs/*", "apps/*"]
```

Each name is a folder that holds a `plussmap.toml`, or a pattern of such folders (`*` stays inside one folder, `**` crosses
folders). A name that ends in `.toml` is that file. The folders are read in order, and a folder's file may itself include
others.

What a folder's `plussmap.toml` holds is what any project file holds: `[target.x]`, `[programs.x]`, `[dependency.x]`, `[all]`
and the rest. What changes is where its words are read from:

| In the folder's file | It means |
| --- | --- |
| `sources`, `exclude`, `each` | patterns from the folder the file is in |
| `include`, `cwd`, `pch`, a `prefix` | folders from the folder the file is in |
| `[all]` | settings for the targets of this file only, not for the whole project |
| `include/` beside the file | on the include path of the targets of this file, and of everything that uses a library of it |
| `deps = ["name"]` | `name` can be a target of another folder; it is checked once the folders are together |
| `[project] deps` | for every target of this file |

The targets and dependencies of every folder join the project's own. A target built by default there is built by default
here, and `pluss test` finds the tests of every folder. Names are shared: a target or dependency name is used once.

`[pack]`, `[package]`, `[profile.x]` and `[option.x]` are read from the project's own file only; in a folder's file they have
no effect. `[generate.x]` is refused there.

## The folders project

`libs/shapes` holds a library and its test, `libs/report` holds a library that uses it, and `apps/areas` holds a program.

<!-- file: c9_folders/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "folders"
include = ["libs/*", "apps/*"]
```
<!-- /file -->

<!-- file: c9_folders/libs/shapes/plussmap.toml -->
`libs/shapes/plussmap.toml`:

```toml
[target.shapes]
type = "static"
sources = ["src/*.cpp"]

[programs.tests]
type = "test"
each = ["tests/*_test.cpp"]
deps = ["shapes"]
```
<!-- /file -->

<!-- file: c9_folders/libs/report/plussmap.toml -->
`libs/report/plussmap.toml`:

```toml
[target.report]
type = "static"
sources = ["src/*.cpp"]
deps = ["shapes"]
```
<!-- /file -->

<!-- file: c9_folders/apps/areas/plussmap.toml -->
`apps/areas/plussmap.toml`:

```toml
[target.areas]
sources = ["main.cpp"]
deps = ["report"]
```
<!-- /file -->

`apps/areas` depends on `report`, which depends on `shapes`. Neither folder says anything about the other's files, and each
header is found because every library's `include/` travels with it.

<!-- file: c9_folders/libs/report/src/table.cpp -->
`libs/report/src/table.cpp`:

```cpp
#include <report/table.h>
#include <shapes/area.h>

std::string describe(double side) {
  return "side " + std::to_string(static_cast<int>(side)) + ": square " + std::to_string(static_cast<int>(square_area(side))) + ", circle " +
         std::to_string(static_cast<int>(circle_area(side)));
}
```
<!-- /file -->

<!-- file: c9_folders/apps/areas/main.cpp -->
`apps/areas/main.cpp`:

```cpp
#include <report/table.h>

#include <iostream>

int main() {
  for (double side : {1.0, 2.0, 3.0}) std::cout << describe(side) << "\n";
}
```
<!-- /file -->

<!-- run: c9_folders | pluss run --target areas -->
```bash
pluss run --target areas
```

```text
side 1: square 1, circle 3
side 2: square 4, circle 12
side 3: square 9, circle 27
```
<!-- /run -->

The test of `libs/shapes` is found from the project's folder:

<!-- run: c9_folders | pluss test -->
```bash
pluss test
```

```text
passed  area_test
1 of 1 tests passed
```
<!-- /run -->

## Build one folder's targets

Name a target to build only it and what it needs. The libraries of the other folders it does not use are not compiled.

<!-- run: c9_folders | pluss build shapes > /dev/null && echo "shapes built" -->
```bash
pluss build shapes > /dev/null && echo "shapes built"
```

```text
shapes built
```
<!-- /run -->

## One name, two folders

A target name belongs to one folder. If two folders use the same name, the build stops and names both files:

<!-- file: c9_clash/libs/second/plussmap.toml -->
`libs/second/plussmap.toml`:

```toml
[target.core]
sources = ["b.cpp"]
```
<!-- /file -->

<!-- run: c9_clash | pluss build 2>&1 -->
```bash
pluss build 2>&1
```

```text
pluss: two targets are called 'core': one in libs/first/plussmap.toml and one in libs/second/plussmap.toml. Give one of them another name
```

The command ends with exit code 2.
<!-- /run -->

## Decisions

| You want | Write |
| --- | --- |
| every folder under `libs/` | `include = ["libs/*"]` |
| every folder below `libs/`, at any depth | `include = ["libs/**"]` |
| one folder, by name | `include = ["apps/areas"]` |
| a file named otherwise | `include = ["tools/build_tools.toml"]` |
| settings for the whole project | put them in the project's own `[all]` |
| settings for one folder only | put them in that folder's `[all]` |

## Pitfalls

- **A pattern that names no `plussmap.toml`.** `include = ["libs/*"]` with nothing under `libs/` stops the build and says which
  entry matched nothing.
- **A folder's file read as if it were the project's.** `sources = ["src/*.cpp"]` in `libs/shapes/plussmap.toml` is
  `libs/shapes/src/*.cpp`. Writing `libs/shapes/src/*.cpp` there looks for `libs/shapes/libs/shapes/src`.
- **A folder file with its own `[generate]`.** It belongs in the project's own file; a folder's file with one is refused.

## Where next

[Chapter 10](10_editor.md) sets up your editor so it sees the same include paths and defines as the build.

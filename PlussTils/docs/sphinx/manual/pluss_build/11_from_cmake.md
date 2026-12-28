# 11. Moving a CMake project to pluss

`pluss` builds without CMake, and a folder can hold both: leave `CMakeLists.txt` where it is, add a `plussmap.toml`, and
build with either. This chapter shows how each part of a `CMakeLists.txt` is written in `plussmap.toml`, then moves a small
project over.

## How it works

`pluss` reads `plussmap.toml`. It never runs CMake and never reads a `CMakeLists.txt`, so the two files are kept in step by
you. The words differ; the ideas are the same: targets, what each is made of, what each needs, and the settings around them.

| In CMake | In `plussmap.toml` |
| --- | --- |
| `project(name)` | `[project] name = "name"` |
| `set(CMAKE_CXX_STANDARD 20)` | `[project] standard = "c++20"` (the default) |
| `add_executable(x a.cpp b.cpp)` | `[target.x] sources = ["a.cpp", "b.cpp"]` |
| `add_executable` for every file of a folder (a `foreach` or `file(GLOB)`) | `[programs.x] each = ["src/*.cpp"]`, or `mains = true` |
| `add_library(x STATIC ...)` | `[target.x] type = "static"` |
| `add_library(x SHARED ...)` | `type = "shared"` |
| `add_library(x MODULE ...)` | `type = "module"` |
| `target_link_libraries(x PRIVATE y z)` | `deps = ["y", "z"]` on `[target.x]` |
| `target_include_directories(x PUBLIC include)` | the folder `include/` is on every target's path; others go in `include = [...]` (`public_include` for users of a library) |
| `target_compile_definitions(x PRIVATE A=1)` | `define = ["A=1"]` (`public_define` for users) |
| `target_compile_options(x PRIVATE -Wall)` | `flags = ["-Wall"]` |
| `target_link_options`, `target_link_libraries(x PRIVATE -lm)` | `link = ["-lm"]` |
| `include_directories(...)`, `add_definitions(...)` for everything | `[all] include = [...]`, `[all] define = [...]` |
| `find_package(X CONFIG REQUIRED)` | `[dependency.x] prefix = "..."`, and `deps = ["x"]` ([chapter 8](08_installed_libraries.md)) |
| `find_package(X)` with `CMAKE_PREFIX_PATH` | `prefix = "${env:X_HOME:-/usual/place}"` |
| `find_package(X QUIET)` and `if(X_FOUND)` | `optional = true`, then `#if PLUSS_HAVE_X` |
| `find_package(X 2.0)` | `version = ">=2.0"` |
| `find_package(Boost COMPONENTS a b)` | `components = ["a", "b"]` |
| `pkg_check_modules(X x)` | `pkg-config = "x"` |
| `FetchContent` / `ExternalProject` of a git repository | `[dependency.x] git = "https://..."` with a `rev` |
| `FetchContent` of an archive | `url` with a `sha256` |
| `add_subdirectory(libs/x)` | `[project] include = ["libs/x"]` ([chapter 9](09_many_folders.md)) |
| `option(NAME "..." ON)` and `if(NAME)` | `[option.name]` with `[target.x.name]` and `[target.x.no-name]` tables, and `--with`/`--without` |
| `if(WIN32)`, `if(APPLE)`, `if(UNIX)` | `[target.x.windows]`, `[target.x.macos]`, `[target.x.linux]` |
| `CMAKE_BUILD_TYPE`, `CMAKE_CXX_FLAGS_RELEASE` | `[profile.name]` and `pluss build --profile name` |
| `enable_testing()`, `add_test(NAME t COMMAND x)` | `type = "test"` on the target, then `pluss test` |
| `configure_file(in out)` | `[generate.name]` with a `template` |
| `add_custom_command(OUTPUT ...)` | `[generate.name]` with a `command` |
| `target_precompile_headers` | `pch = "header.h"` |
| `set(CMAKE_EXPORT_COMPILE_COMMANDS ON)` | nothing: `plussmap.commands.json` is written by every build ([chapter 10](10_editor.md)) |
| `install(TARGETS ...)`, `cpack` | `pluss package` with `[package]` |
| `cmake --build . -j8` | `pluss build --jobs 8` |
| `ctest -R pattern` | `pluss test pattern` |
| `cmake -B build` | nothing to configure: `pluss build` |

Two things CMake users miss at first, and what to do:

- **There is no configure step and no `build/` folder to make.** `pluss build` plans and builds in one command, and keeps its
  files in a cache folder; `--build-dir folder` puts them in a folder you choose.
- **There is no cache of options.** A setting is in `plussmap.toml`, an environment variable, or on the command line.

## A project that builds with CMake

`inventory` has a library, two programs, a test, a library it found with `find_package`, and a program that is optional.

<!-- file: c11_cmake/CMakeLists.txt -->
`CMakeLists.txt`:

```text
cmake_minimum_required(VERSION 3.20)
project(inventory CXX)
set(CMAKE_CXX_STANDARD 20)

option(WITH_AUDIT "build the audit program" ON)

list(APPEND CMAKE_PREFIX_PATH ${CMAKE_SOURCE_DIR}/vendor/records)
find_package(records CONFIG REQUIRED)

add_library(stock src/stock.cpp)
target_include_directories(stock PUBLIC include)

add_executable(inventory src/main.cpp)
target_link_libraries(inventory PRIVATE stock records::records)
target_compile_definitions(inventory PRIVATE SHOP_NAME="north")

if(WITH_AUDIT)
  add_executable(audit src/audit.cpp)
  target_link_libraries(audit PRIVATE stock)
endif()

enable_testing()
add_executable(stock_test tests/stock_test.cpp)
target_link_libraries(stock_test PRIVATE stock)
add_test(NAME stock COMMAND stock_test)
```
<!-- /file -->

Written for `pluss`, line for line:

<!-- file: c11_cmake/plussmap.toml -->
`plussmap.toml`:

```toml
[project]
name = "inventory"

[dependency.records]
prefix = "vendor/records"

[target.stock]
type = "static"
sources = ["src/stock.cpp"]

[target.inventory]
sources = ["src/main.cpp"]
deps = ["stock", "records"]
define = ["SHOP_NAME=\"north\""]

[target.audit]
sources = ["src/audit.cpp"]
deps = ["stock"]
default = false

[target.stock_test]
type = "test"
sources = ["tests/stock_test.cpp"]
deps = ["stock"]
```
<!-- /file -->

What became of each CMake line:

| CMake | `plussmap.toml` |
| --- | --- |
| `project(inventory CXX)`, `CMAKE_CXX_STANDARD 20` | `name = "inventory"`; C++20 is the default |
| `find_package(records CONFIG REQUIRED)` with `CMAKE_PREFIX_PATH` | `[dependency.records] prefix = "vendor/records"`: required unless `optional = true` |
| `add_library(stock ...)` and `target_include_directories(stock PUBLIC include)` | `[target.stock] type = "static"`; `include/` is found without a line |
| `add_executable(inventory ...)` with `target_link_libraries(... stock records::records)` | `deps = ["stock", "records"]` |
| `target_compile_definitions(inventory PRIVATE SHOP_NAME="north")` | `define = ["SHOP_NAME=\"north\""]` |
| `if(WITH_AUDIT)` around `audit` | `default = false`: built when named |
| `enable_testing()`, `add_test(...)` | `type = "test"` |

Build and run each program, and the test:

<!-- run: c11_cmake | pluss run --target inventory -->
```bash
pluss run --target inventory
```

```text
north: 6 units, records level 3
```
<!-- /run -->

<!-- run: c11_cmake | pluss test -->
```bash
pluss test
```

```text
passed  stock_test
1 of 1 tests passed
```
<!-- /run -->

`audit` is not built by `pluss build` or `pluss test`, and is built when named:

<!-- run: c11_cmake | pluss run --target audit -->
```bash
pluss run --target audit
```

```text
audit: 0 units left
```
<!-- /run -->

`CMakeLists.txt` stays. `cmake -B build` still configures the folder, and `pluss build` builds it with no `build/` folder
at all. Move at your own pace: one folder, then the next.

## What `pluss` does not do

- **It does not read CMake's language.** A `CMakeLists.txt` with logic (`foreach`, functions, generator expressions) is moved
  by writing what it produces. `pluss` reads CMake's files only for what an installed library describes.
- **It has no `install()` of a library for others to `find_package`.** `pluss package` makes a download of programs and
  headers. A project that uses another is joined by [`include`](09_many_folders.md) or by a [`[dependency]`](06_third_party.md)
  with a `path`, not by an installed package.
- **It has no C++20 modules.** Sources are compiled as ordinary translation units.

## Decisions

| You have | Do |
| --- | --- |
| one `CMakeLists.txt` for a small project | write one `plussmap.toml` and build with both for a while |
| a tree of `CMakeLists.txt` | one `plussmap.toml` per folder, joined by `include` |
| many `add_executable` in a loop | `[programs.x]` with `each` and `{file}` in `name`, or `mains = true` |
| libraries found with `find_package` | a `[dependency.x]` for each, with its `prefix` |
| `FetchContent` | `git` and `rev`, or `url` and `sha256` |
| a library only some machines have | `optional = true` and `#if PLUSS_HAVE_X` |

## Pitfalls

- **Two build files that drift.** The words you change in one are not changed in the other. While both exist, check both.
- **`PRIVATE` and `PUBLIC`.** In `plussmap.toml` a target's `include`, `define`, `flags` and `link` are its own; the `public_`
  forms reach what uses it. A library whose `include/` is its folder needs no line.
- **A glob that picked up a test.** CMake's `file(GLOB)` lists whatever the pattern matches. `[programs.x] each` does the
  same, with `exclude = [...]` to leave files out and `mains = true` to take only the files that have a `main()`.

## Where next

[Chapter 12](12_decisions_pitfalls.md) helps you choose between the forms and reads the messages for a map that is wrong.

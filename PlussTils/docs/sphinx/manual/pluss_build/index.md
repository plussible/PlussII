# Build with pluss

This guide takes you from one `.cpp` file to a project with many programs, shared libraries, tests and third-party
code, using only `pluss`. Each chapter adds one idea to the one before. Every file and every output in it comes from a
program that was built and run, and each project is kept in `PlussTils/examples/pluss_build/`.

| Chapter | You will be able to |
| --- | --- |
| [1. One file](01_one_file.md) | run a single file, pass it arguments, and read its errors |
| [2. A folder, with no build file](02_folder.md) | build a project from `src/`, `lib/`, `include/` and `tests/`, and write its `plussmap.toml` with `pluss init` |
| [3. Your first plussmap.toml](03_first_map.md) | write a `plussmap.toml` by hand for one program |
| [4. Several programs and tests](04_programs_tests.md) | build a program for every file in a folder, and run tests |
| [5. Libraries](05_libraries.md) | share code between programs and let one library use another |
| [6. Third-party code](06_third_party.md) | use a library that is installed on the machine or kept beside the project |
| [7. A large project](07_large_project.md) | put it together: folders, generated files, options and your own ways of building |
| [8. Decisions and pitfalls](08_decisions_pitfalls.md) | choose between the forms, and read the messages when a file is wrong |

The `pluss` commands work the same on macOS, Linux and Windows; the shell lines around them in this guide are for a Unix shell. `pluss` builds with the C++ compiler alone, so no other tool is
needed. The [command reference](../../api/cli.md) lists every command, and the
[project file reference](../../api/cli-project-file.md) lists every key.

```{toctree}
:hidden:

01_one_file
02_folder
03_first_map
04_programs_tests
05_libraries
06_third_party
07_large_project
08_decisions_pitfalls
```

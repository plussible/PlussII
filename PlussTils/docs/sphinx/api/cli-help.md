# pluss help

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss help`, or `pluss` alone, lists the commands. `pluss help <command>` gives the whole page for one command: its
forms, every argument and option, what it writes, its exit codes and examples. `pluss help kernel install` does the same
for a kernel command, and `pluss <command> --help` is the same as `pluss help <command>`. Two more pages cover the
[project file](cli-project-file.md), `pluss help plussmap.toml`, and the [environment variables](cli-environment.md),
`pluss help environment`. A word that is not a command is named, and the list follows.

## Usage

```text
pluss help
pluss help <command>
pluss help kernel <subcommand>
pluss <command> --help
pluss help plussmap.toml
pluss help environment
```

The exit code is 0 for a page that exists, and 2 for a word that is not a command.

## Examples

### Example 1: the list of commands

```bash
pluss help
```

```text
pluss 0.0.7 (development)

  pluss run --target name ... [-- args]             build and run programs of the project here (plussmap.toml)
  pluss run --project [-- args]                     build and run every program of the project here
  pluss run program.cpp [more.pls ...] [-- args]     build each program (a file with main) and run it; the
                                                     .cpp beside each local header it includes is built in
  pluss build program.cpp [more.cpp ...]             build the files without running them
  pluss build --target name ...                      build programs and libraries of the project, and what they use
  pluss build --project                              build the whole project
  pluss package [--out folder] [--suffix name]       lay out and zip the download [package] describes
  pluss cache [clean [--older-than days] [--dry-run]] list the build cache, or remove the old build folders
  pluss install --prefix folder [name ...]           put the project's libraries and headers in a folder others can use
  pluss test [name ...]                             build and run the project's tests, several at once
  pluss check file.cpp|file.pls [--json]             build without running; list errors (- reads stdin)
  pluss update [--check] [--yes] [--dir folder]      download the newest release and make `pluss` run it
  pluss doc name [--full] [--link | --open]          a method's or type's documentation, here in the terminal
  pluss ask [--search | --provider ollama|openai --model name] question
                                                     compose supported code, find docs, or ask your model
      --offline | --refresh    use bundled docs only | check the published docs now
      --json                   print the answer as one JSON object
  pluss chronicle [N] [--include-source] [--stdout]  explain the last failure: what, where, and where to begin
  pluss chronicle -                                  the same for text piped in: program 2>&1 | pluss chronicle -
  pluss chronicle --list | --clear                   the failures kept on this machine (only here) | delete them
  pluss find name --prefix folder                    show what pluss works out about an installed library
  pluss new name                                     start a project in a new folder
  pluss init [folder]                                write the plussmap.toml that a folder's layout stands for
  pluss kernel install [options]                     add the PlussII C++ kernel to Jupyter and VS Code
  pluss kernel install name                          another kernel beside the others, named (and shown as) name
  pluss kernel check [--fix] [notebook ...]          check the kernel and VS Code, and the notebooks named
  pluss kernel list                                  the installed kernels: name and path
  pluss kernel rename old new                        give a kernel another name
  pluss kernel remove name [name ...]                unregister kernels and delete their libraries
  pluss kernel clean [--yes]                         remove kernels whose download is gone, after asking
  pluss kernel prepare                               make what the kernels need from the download in use
  pluss kernel purge [--yes]                         remove every PlussII kernel, after asking
  pluss setup [--dir folder] [--remove]              make `pluss` a command in every new terminal, or undo that
  pluss doctor                                       check that this machine can build
  pluss version                                      print the version
  pluss help [command]                               show all commands or help for one command

pluss builds programs and plussmap.toml projects itself with the C++ compiler (CXX, CXXFLAGS and LDFLAGS are
honoured; on Windows it is clang++); no CMake is needed. A folder with only a CMakeLists.txt is built with CMake,
and PLUSS_USE_CMAKE=1 builds programs with CMake too.
Set PLUSS_CMAKE_ARGS to add arguments to the CMake configure step.

Run 'pluss help <command>' for everything about one command.
```

### Example 2: one command in full

```bash
pluss help init
```

```text
pluss init - write out the plussmap.toml that your folder already stands for

USAGE
  pluss init [folder]                     default: the current folder

  A folder with sources in src/ or lib/ can be built with no file at all. Run pluss init when you want to change
  something (a flag, a dependency, an option): it writes the plussmap.toml describing what was being built, for you to
  edit. See: pluss help plussmap.toml

EXIT CODE
  0 written; 1 there is already a plussmap.toml, or there are no sources in src/ or lib/; 2 more than one folder given.

EXAMPLE
  pluss init
  pluss build --project
```

### Example 3: the same with `--help`

```bash
pluss init --help | head -n 3
```

```text
pluss init - write out the plussmap.toml that your folder already stands for

USAGE
```

### Example 4: a command with subcommands

```bash
pluss help kernel list
```

```text
pluss kernel list - show the installed PlussII kernels

USAGE
  pluss kernel list

  Prints each kernel's name and the download it runs, and marks one that cannot start.
```

### Example 5: a word that is not a command

```bash
pluss compile 2>&1 | head -n 4; echo "exit code: ${PIPESTATUS[0]}"
```

```text
pluss: unknown command 'compile'

pluss 0.0.7 (development)

exit code: 2
```

## See also

[`pluss version`](cli-version.md) · [The project file](cli-project-file.md) · [Environment variables](cli-environment.md)

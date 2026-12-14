# pluss version and help

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss version` prints the version and channel of the download this `pluss` belongs to. `pluss help`, or `pluss` alone,
lists the commands. Add a command name to see just its usage and description.
For example, `pluss help run` shows both run forms, and `pluss help kernel` lists the kernel subcommands.

## Usage

```text
pluss version
pluss help [command]
```

## Examples

### Example 1: which download is this?

```bash
pluss version
```

```text
0.0.6 development
```

### Example 2: using it in a script

The first word is the version and the second the channel.

```bash
read number channel <<< "$(pluss version)"; echo "version=$number channel=$channel"
```

```text
version=0.0.6 channel=development
```

### Example 3: the list of commands

```bash
pluss help
```

```text
pluss 0.0.6 (development)

  pluss run [--target name] [-- args]               build and run a program of the project here: pluss.toml, or
                                                     with no file at all, src/ lib/ include/ tests/
  pluss build [target ...]                          build the project's targets
  pluss package [--out folder] [--suffix name]       lay out and zip the download [package] describes
  pluss test [name ...]                             build and run the project's tests, several at once
      --release | --debug | --profile name   --with name | --without name   --jobs N   --build-dir path   --clean   --verbose   -k (keep going)
  pluss run program.cpp [more.cpp ...] [-- args]     build each program (a file with main) and run it; the
                                                     .cpp beside each local header it includes is built in
      --release | --debug     build type (default: RelWithDebInfo)
      --verbose               show the build output
      --clean                 discard the cached build first
      --jobs N                how many files to compile at once (default: the cores, up to 8)
      --report[=page.html]    also write one page of everything it printed and showed (tables, plots)
      --parallel              run the programs at the same time (outputs printed whole, in order)
  pluss check file.cpp [--json]                      build without running; list errors (- reads stdin)
  pluss new name                                     start a project in a new folder
  pluss init [folder]                                write the pluss.toml that a folder's layout stands for
  pluss kernel install [options]                     add the PlussII C++ kernel to Jupyter and VS Code
  pluss kernel install name                          another kernel beside the others, named (and shown as) name
  pluss kernel check [--fix] [notebook ...]          check the kernel and VS Code, and the notebooks named
  pluss kernel list                                  the installed kernels: name and path
  pluss kernel rename old new                        give a kernel another name
  pluss kernel remove name [name ...]                unregister kernels and delete their libraries
  pluss kernel clean [--yes]                         remove kernels whose download is gone, after asking
  pluss kernel purge [--yes]                         remove every PlussII kernel, after asking
  pluss setup [--dir folder] [--remove]              make `pluss` a command in every new terminal, or undo that
  pluss doctor                                       check that this machine can build
  pluss version                                      print the version

pluss builds programs and pluss.toml projects itself with the C++ compiler (CXX, CXXFLAGS and LDFLAGS are
honoured; on Windows it is clang++); no CMake is needed. A folder with only a CMakeLists.txt is built with CMake,
and PLUSS_USE_CMAKE=1 builds programs with CMake too.
Set PLUSS_CMAKE_ARGS to add arguments to the CMake configure step.
```

### Example 4: a word that is not a command

```bash
pluss compile 2>&1 | head -n 4
```

```text
pluss: unknown command 'compile'

pluss 0.0.6 (development)
```

## See also

[`pluss doctor`](cli-doctor.md) · [`pluss setup`](cli-setup.md)

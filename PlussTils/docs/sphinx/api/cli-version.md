# pluss version and help

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss version` prints the version and channel of the download this `pluss` belongs to. `pluss help`, or `pluss` alone,
lists the commands. `pluss help <command>` gives the whole page for one command: its forms, every argument and option,
what it writes, its exit codes and examples. `pluss help kernel install` does the same for a kernel command, and
`pluss <command> --help` is the same as `pluss help <command>`. Two more pages cover the
[project file](cli-project-file.md), `pluss help plussmap.toml`, and the environment variables,
`pluss help environment`.

## Usage

```text
pluss version
pluss help [command [subcommand]]
pluss <command> --help
```

## Notes after the version

`pluss version` prints the version line on standard output. Up to two notes follow it on the error stream, so a script
that reads the version line is not affected:

- **Another download is in use.** When the `pluss` command in your terminals (the link that `pluss setup` made at
  `~/.pluss/bin/pluss`) runs a different download than the one you just ran, the note names that download and the
  command that switches to this one: `<this download>/bin/pluss setup`. Downloading a newer zip does not change which
  download your terminals run; running its `setup` does.
- **A newer release can be downloaded.** A Steady download compares its version number with the published one. A
  Transient download compares the build it was made from with the published Transient. A download built from source is
  not compared. A note looks like this:

```text
A newer PlussII is available: 0.0.9 (this is 0.0.6).
Download it at https://plussible.org/download, then run its bin/pluss setup.
```

The published list is asked for at most once a day, kept in the cache folder, and sends nothing but the request itself.
No note is printed when there is no network. `PLUSS_NO_UPDATE_CHECK=1` prints the version line only and makes no
request.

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

  pluss run [--target name] [-- args]               build and run a program of the project here: plussmap.toml, or
                                                     with no file at all, src/ lib/ include/ tests/
  pluss run program.cpp [more.cpp ...] [-- args]     build each program (a file with main) and run it; the
                                                     .cpp beside each local header it includes is built in
  pluss build [target ...]                          build the project's targets
  pluss package [--out folder] [--suffix name]       lay out and zip the download [package] describes
  pluss test [name ...]                             build and run the project's tests, several at once
  pluss check file.cpp [--json]                      build without running; list errors (- reads stdin)
  pluss doc name [--full] [--link | --open]          a method's or type's documentation, here in the terminal
  pluss ask [--search | --provider ollama|openai --model name] question
                                                     compose supported code, find docs, or ask your model
      --offline | --refresh    use bundled docs only | check the published docs now
  pluss chronicle [N] [--include-source] [--stdout]  explain the last failure: what, where, and where to begin
  pluss chronicle -                                  the same for text piped in: program 2>&1 | pluss chronicle -
  pluss chronicle --list | --clear                   the failures kept on this machine (only here) | delete them
  pluss new name                                     start a project in a new folder
  pluss init [folder]                                write the plussmap.toml that a folder's layout stands for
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
  pluss help [command]                               show all commands or help for one command

pluss builds programs and plussmap.toml projects itself with the C++ compiler (CXX, CXXFLAGS and LDFLAGS are
honoured; on Windows it is clang++); no CMake is needed. A folder with only a CMakeLists.txt is built with CMake,
and PLUSS_USE_CMAKE=1 builds programs with CMake too.
Set PLUSS_CMAKE_ARGS to add arguments to the CMake configure step.

Run 'pluss help <command>' for everything about one command.
```

### Example 4: a word that is not a command

```bash
pluss compile 2>&1 | head -n 4
```

```text
pluss: unknown command 'compile'

pluss 0.0.6 (development)
```

### Example 5: one command in full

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
  pluss build
```

## See also

[`pluss doctor`](cli-doctor.md) · [`pluss setup`](cli-setup.md)

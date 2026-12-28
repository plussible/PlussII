# pluss install

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss install` puts the libraries of your project in a folder, with their headers and the records other tools read, so
another project can use them without knowing how they were built. It is not the notebook kernel: to register one, see
[`pluss kernel install`](cli-kernel/install.md).

## Usage

```text
pluss install --prefix folder [name ...] [options]
```

The libraries named (every static or shared library of the project when none is named) are built, and with them the
libraries they use. Under the folder:

| Path | What it holds |
|---|---|
| `include/` | the headers found below each library's `public-include` folders |
| `lib/` | the library files |
| `lib/pkgconfig/<name>.pc` | the record for pkg-config, which also names the libraries it uses, its `public-define` and its link words |
| `lib/cmake/<name>/<name>Config.cmake` | the record for CMake's `find_package`; it makes the imported target `<name>::<name>`, found from the folder of the file so the whole folder can move |

A project that uses what was installed writes `prefix = "folder"` under [`[dependency.name]`](cli-project-file.md), or one
`prefix` under `[project]` for every installed library, and lists the names in `deps`.

| Option | Meaning |
|---|---|
| `--prefix folder` | where to install; required, and made when it is not there |
| `name ...` | the libraries to install; a program or a test is refused |
| `--with name`, `--without name` | turn an `[option.name]` of `plussmap.toml` on or off |
| `--profile name` | the way to build; the default for an install is `release` |
| `--platform name` | build for a [`[platform.name]`](cli-platforms.md) |
| `--jobs N` | how many files to compile at once, 1 to 999 |
| `--build-dir path` | put the build in this folder instead of the cache |
| `--clean` | discard what was built and start again |
| `--verbose` | show every command as it runs |
| `-k`, `--keep-going` | carry on past a failed step and report every failure |
| `--project folder` | the project to install, when you are not inside it |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | the libraries were installed |
| `1` | the build failed, or something could not be installed |
| `2` | there is no `--prefix`, a name is no library, the project has no library, or the command line is wrong |

## What is not installed

- A dependency named in `deps` that comes from a `[dependency]` table (an installed library or one built from source) is
  not copied: a note names it, and the users of the library supply it themselves.
- A library whose link words name a file of this machine is refused. Name a system library by its plain name.
- On Windows only static libraries are installed.

## Examples

### Example 1: install two libraries and use them

`plussmap.toml` of the library project:

```toml
[project]
name = "geo"

[target.base]
type = "static"
sources = ["src/base.cpp"]
public-include = ["include"]

[target.geo]
type = "static"
sources = ["src/geo.cpp"]
deps = ["base"]
public-include = ["include"]
public-define = ["GEO_ON=1"]
```

```bash
pluss install --prefix ../deps
```

Both libraries are built and installed, with `geo.pc` requiring `base`. In another project:

```toml
[project]
name = "user"
prefix = "../deps"

[executables]
folder = "src"
main = ["geo"]
```

### Example 2: install one library

```bash
pluss install --prefix ../deps geo
```

Installs `geo` and the library it uses, `base`.

### Example 3: a program is refused

```bash
pluss install --prefix ../deps demo
```

```text
pluss install: 'demo' is a program, not a library: pluss install puts libraries (static or shared) in place
```

### Example 4: no folder

```bash
pluss install
```

```text
pluss install: --prefix names the folder to install into (to set up a notebook kernel, run pluss kernel install; to set up PlussII itself, pluss setup)
```

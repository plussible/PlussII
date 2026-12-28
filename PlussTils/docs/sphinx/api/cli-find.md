# pluss find

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss find` prints what `pluss` works out about a library installed in a folder: the include folders, defines, flags and
libraries a build would add, and the files they were read from. A `[dependency.name]` with a `prefix` and nothing else is
built from exactly this, so the command shows what a build will use, and its answer can be written into `plussmap.toml`
by hand where something should be different.

## Usage

```text
pluss find name --prefix folder [--component name ...] [--search folder ...]
```

| Argument | Meaning |
|---|---|
| `name` | the library, as it is named in `plussmap.toml` |
| `--prefix folder` | where it is installed: the folder that holds `include/` and `lib/` |
| `--component name` | a compiled part of a large library, as in `--component filesystem`; give it once for each |
| `--search folder` | another folder to look in for libraries this one needs; the folders of `CMAKE_PREFIX_PATH` are looked in too |

## How it looks

In this order, stopping at the first that answers: a rule for Torch; the CMake package records under `lib/cmake`; the
pkg-config file under `lib/pkgconfig`; the folder's `include/` and the libraries in `lib/` that carry the name. All of it is
read as text: no other program is started.

## Exit codes

| Code | Meaning |
|---|---|
| 0 | the library was found |
| 1 | nothing in the folder describes it; the message names what was looked for |
| 2 | the command line is wrong |

See [Dependencies](cli-dependencies.md) for the `plussmap.toml` side.

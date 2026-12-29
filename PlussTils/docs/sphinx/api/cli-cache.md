# pluss cache

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss` builds into a cache folder of its own: one build folder for each project and way of building (`--profile`,
`--with`, `--platform`), and one for the programs you run with `pluss run file.cpp`. They hold only what can be built
again, and they grow. `pluss cache` lists them, and `pluss cache clean` removes the old ones.

## Usage

```text
pluss cache
pluss cache clean [--older-than days] [--dry-run] [--yes]
```

`pluss cache` prints where the cache is, how many build folders it holds and their total size, then one line for each,
oldest first: its size, when it was last used, and what it is for. It also gives the size of the downloads kept beside
them (the sources of dependencies and the third-party packs), which `pluss cache clean` never touches.

| Option of `clean` | Meaning |
|---|---|
| `--older-than days` | remove the build folders not used for this many days; the default is 30, and 0 means every one of them |
| `--dry-run` | list what would be removed, and remove nothing |
| `--yes` | do not ask first when `--older-than 0` removes every build folder |

A build folder used within the last hour is never removed, so a build that is running is safe. The next build of a project
whose folder was removed starts from scratch, and is as slow as its first.

The cache is in `~/Library/Caches/pluss` on macOS, `~/.cache/pluss` on Linux (or `XDG_CACHE_HOME`), and
`%LOCALAPPDATA%\pluss\cache` on Windows. The environment variable `PLUSS_CACHE_DIR` puts it elsewhere.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | listed, or cleaned |
| `1` | a folder could not be removed, or the answer to the question was not yes |
| `2` | the command line is wrong |

## Examples

### Example 1: see what the cache holds

```bash
pluss cache
```

```text
the build cache is /tmp/pluss_doc/cache
1 build folder, 19.4 KB (all of it can be built again)
    19.4 KB   within the hour  /private/tmp/pluss_doc/shop/plussmap.toml (relwithdebinfo)
sources: 0.0 KB (downloads; `pluss cache clean` leaves them)
pluss cache clean removes the build folders not used for 30 days; --older-than days changes that, --dry-run only lists.
```

### Example 2: look before removing

```bash
pluss cache clean --dry-run
```

```text
    19.4 KB       40 days ago  /private/tmp/pluss_doc/shop/plussmap.toml (relwithdebinfo)
would remove 1 build folder, 19.4 KB (--dry-run: nothing was removed)
```

### Example 3: remove the old

```bash
pluss cache clean
```

```text
    19.4 KB       40 days ago  /private/tmp/pluss_doc/shop/plussmap.toml (relwithdebinfo)
removed 1 build folder, 19.4 KB
```

### Example 4: a wrong number of days

```bash
pluss cache clean --older-than many
```

```text
pluss cache clean: --older-than needs a number of days (0 means every build folder)
```

The command ends with exit code 2.

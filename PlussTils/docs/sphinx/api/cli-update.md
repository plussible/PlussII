# pluss update

```{raw} html
<meta name="pluss-doc-kind" content="reference">
```

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss update` installs the newest PlussII release for this machine and makes the `pluss` command in your terminals run
it. Downloading a newer zip does not change which download your terminals run; this command, or running the new
download's `setup`, does. [`pluss version`](cli-version.md) says when a newer release exists.

## Usage

```text
pluss update [--check] [--yes] [--channel steady|transient] [--dir folder] [--cpu] [--no-path] [--force]
```

## What it does

1. Reads the list of published releases (`SHA256SUMS.txt`) of the channel and picks the file for this machine.
2. Compares it with this download. A Steady download compares version numbers. A Transient download compares the commit
   it was built from with the published one. With nothing newer it says so and stops.
3. Names the file and its size and asks `Download and install it? [y/N]`. Nothing is downloaded before a yes.
4. Downloads it, checks it against the published checksum, and unpacks it.
5. Puts it in `~/.pluss/sdk/<channel>`, replacing the copy there, and runs its `pluss setup`.

## Where it installs

| Option | The copy goes in | `pluss` is set up in |
|---|---|---|
| none | `~/.pluss/sdk/<channel>` | `~/.pluss/bin` |
| `--dir folder` | `folder/sdk/<channel>` | `folder/bin` |

This is the place the install script uses, so the two can be mixed. A download you unzipped yourself is never changed
or removed: after an update it is simply no longer the one your terminals run, and you can delete it when you like. A
failed step leaves the old copy in place.

## Options

| Option | Effect |
|---|---|
| `--check` | says whether a newer release exists and where it would go; downloads nothing |
| `--yes` | does not ask; required when no one is at the terminal |
| `--channel name` | `steady` or `transient`; the default is the channel of this download, and a download built from source has none |
| `--dir folder` | installs under `folder` instead of `~/.pluss` |
| `--cpu` | takes the download without a GPU backend |
| `--no-path` | makes the link only; you add the folder to `PATH` |
| `--force` | installs even when this download is already the newest |

## Flavours

A copy keeps its flavour. A download whose folder is named like its zip says which it is (`-mps`, `-cuda`, or neither). A
copy made by an earlier update remembers it. Anything else takes what the install script does: Apple Silicon Macs the `mps` one, every other machine the plain
one. A Linux copy that is the `cuda` download stays on `cuda`. `--cpu` asks for the plain one.

## After an update

Notebook kernels follow the download that `pluss setup` chose, and the update runs it, so every kernel runs the new
download the next time it starts. The update first makes what they need from it ([`pluss kernel prepare`](cli-kernel/prepare.md)),
so no kernel waits for it. A kernel made by a version before this one stays on its old download until
`pluss kernel check --fix` makes it follow; `pluss kernel clean` removes what is left.

On Windows a running program cannot be replaced. When the copy you are running is the one in `<channel>`, the new copy
goes in `<channel>-2` instead, and the next update puts it back. The download is checked with `certutil` and unpacked
with `tar`, which Windows provides.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | it is installed, or there is nothing newer |
| `1` | a step failed; nothing was changed |
| `2` | the command line is wrong |

## Examples

### Example 1: is there something newer?

`--check` downloads nothing and changes nothing. Run from a download older than the newest release, it names the file, its size and where it would go. `--dir` moves that place, and the channel is `steady` here because it is named.

```bash
pluss update --check --channel steady --dir /tmp/plussii-demo
```

```text
A newer steady release is available: plussii-cpp-0.0.7-Darwin-arm64-mps.zip (118 MB).
It will be installed in /tmp/plussii-demo/sdk/steady,
and the pluss command in your terminals will run it.
```

### Example 2: the plain download instead of the GPU one

`--cpu` takes the download without a GPU backend, so on an Apple Silicon Mac the name loses `-mps`.

```bash
pluss update --check --channel steady --dir /tmp/plussii-demo --cpu
```

```text
A newer steady release is available: plussii-cpp-0.0.7-Darwin-arm64.zip (118 MB).
It will be installed in /tmp/plussii-demo/sdk/steady,
and the pluss command in your terminals will run it.
```

### Example 3: a channel that does not exist

```bash
pluss update --channel nightly --check
```

```text
pluss update: the channel is steady or transient, not 'nightly'.
```

The command ends with exit code 2.

### Example 4: an option that does not exist

```bash
pluss update --bogus
```

```text
pluss update: unknown option '--bogus'. See: pluss help update
```

The command ends with exit code 2.

## See also

- [pluss version](cli-version.md)
- [pluss help](cli-help.md)
- [pluss setup](cli-setup.md)

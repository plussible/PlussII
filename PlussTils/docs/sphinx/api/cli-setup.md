# pluss setup

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss` lives in the `bin` folder of a download. `pluss setup` makes it a command in every new terminal, so you can
type `pluss` from any folder.

## Usage

```text
pluss setup [--dir folder] [--no-path]
pluss setup --remove [--dir folder]
```

| Option | Meaning |
|---|---|
| `--dir folder` | keep the pointer in `folder/bin` instead of `~/.pluss/bin` |
| `--no-path` | make the pointer and leave your `PATH` for you to change |
| `--remove` | undo: take the pointer and the `PATH` line away |

Setup puts a link to this `pluss` in one folder of your own (`~/.pluss/bin`, or `folder/bin` with `--dir`; on Windows the
link is a file called `pluss.cmd`) and adds that folder to your `PATH`, once, saying which file it changed. On macOS and
Linux the change is one marked line in your shell's startup file (the one `SHELL` names, and `ZDOTDIR` for zsh); on
Windows it is your user `PATH`. Run it once from the download, by its path. Running `setup` from a newer download moves the
link to it. There is one such line: setting up with `--dir` moves it to that folder. After unpacking a newer download, run `setup` from the new one: only the pointer moves. The download
itself is never changed. On Windows, run `.\pluss.exe setup` in PowerShell.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | done |
| `1` | something could not be written; the message says what to do by hand |
| `2` | the command line is wrong |

## Examples

### Example 1: setting up

Run it once from the download's `bin` folder.

```bash
pluss setup
```

```text
pluss now means ~/plussii/bin/pluss
Added ~/.pluss/bin to your PATH in ~/.zshrc
Open a new terminal, then type: pluss doctor
```

```bash
ls -l ~/.pluss/bin | tail -n +2 | awk '{print $9, $10, $11}'
```

```text
pluss -> ~/plussii/bin/pluss
```

Open a new terminal and `pluss` works from every folder. Running `setup` again changes nothing it does not need to:

```bash
pluss setup
```

```text
pluss now means ~/plussii/bin/pluss
Your PATH already has it; type: pluss doctor
```

### Example 2: a folder of your choosing

```bash
pluss setup --dir ~/tools/pluss
```

```text
pluss now means ~/plussii/bin/pluss
Added ~/tools/pluss/bin to your PATH in ~/.zshrc
Open a new terminal, then type: pluss doctor
```

```bash
~/tools/pluss/bin/pluss version
```

```text
0.0.7 development
```

```bash
pluss setup --remove --dir ~/tools/pluss
```

```text
Removed ~/tools/pluss/bin/pluss
Took the PATH line out of ~/.zshrc
pluss is no longer set up. The download itself was not touched.
```

### Example 3: keeping your `PATH` your own

```bash
pluss setup --remove
```

```text
Removed ~/.pluss/bin/pluss
pluss is no longer set up. The download itself was not touched.
```

```bash
pluss setup --no-path
```

```text
pluss now means ~/plussii/bin/pluss
Add ~/.pluss/bin to your PATH to type `pluss` from anywhere.
```

### Example 4: removing it, and an option it does not have

```bash
pluss setup --remove
```

```text
Removed ~/.pluss/bin/pluss
pluss is no longer set up. The download itself was not touched.
```

```bash
pluss setup --everywhere
```

```text
pluss setup: takes --dir <folder>, --remove or --no-path, not '--everywhere'
```

The command ends with exit code 2.

## See also

[`pluss doctor`](cli-doctor.md) · [`pluss version`](cli-version.md)

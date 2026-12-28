# pluss version

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss version` prints the version and channel of the download this `pluss` belongs to. To list the commands, see
[`pluss help`](cli-help.md).

## Usage

```text
pluss version
pluss --version
```

`pluss --version` is the same command.

The first line is the version and the channel, for example `0.0.7 steady`. A Transient has no release number and gives its
name, for example `transient-mps` (the flavour of the download follows the name). The list of published releases
(`https://plussii.com/release-manifest.json`) is asked for at most once a day and kept in the cache folder; nothing but
that request is sent, and nothing is said when there is no network.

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
A newer PlussII is available: 0.0.9 (this is 0.0.7).
Download it at https://plussii.com/download, then run its bin/pluss setup.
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
0.0.7 development
```

### Example 2: using it in a script

The first word is the version and the second the channel.

```bash
read number channel <<< "$(pluss version)"; echo "version=$number channel=$channel"
```

```text
version=0.0.7 channel=development
```

## See also

[`pluss help`](cli-help.md) · [`pluss doctor`](cli-doctor.md) · [`pluss setup`](cli-setup.md) · [Environment variables](cli-environment.md)

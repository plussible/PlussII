# pluss kernel clean

[Back to the command reference](../cli.md) · [pluss kernel](../cli-kernel.md) · [Notebooks guide](../../manual/tils-notebook.md)

Removes what is left behind: kernels pinned to a download that is gone, and notebook library folders that no kernel uses any more (the ones of downloads you have moved on from).
Kernels that work are kept. It lists what it would remove and asks first.

```text
pluss kernel clean [--yes]
```

`--yes` answers for you. Where there is no one to ask, as in a script, nothing is removed without it.

## Examples

### Example 1: nothing to do

```bash
pluss kernel clean
```

```text
Nothing to clean: every PlussII kernel can start and every library folder belongs to one.
```

### Example 2: a pinned kernel whose download is gone

The kernel `frozen` was installed with `--pin` on a download that has since been deleted. Its notebook library folder is
no longer used by any kernel either.

```bash
pluss kernel clean --yes
```

```text
These kernels cannot start, because what they run is gone:
  name     path
  frozen   ~/old-plussii   (missing)
These library folders belong to no kernel:
  ~/.pluss/libs/37eb1e5948a079c9
removed the kernel 'frozen'
deleted ~/.pluss/libs/37eb1e5948a079c9
```

Without `--yes`, and where there is no one to ask, nothing is removed and the command ends with exit code 1.

### Example 3: a folder no kernel uses

```bash
mkdir -p ~/.pluss/kernels/old-experiment
```

```bash
pluss kernel clean --yes
```

```text
These library folders belong to no kernel:
  ~/.pluss/kernels/old-experiment
deleted ~/.pluss/kernels/old-experiment
```

```bash
pluss kernel list
```

```text
  name    path
  pluss   ~/plussii
```

## See also

[`pluss kernel list`](list.md) · [`pluss kernel purge`](purge.md)

# pluss kernel clean

[Back to the command reference](cli.md) · [pluss kernel](cli-kernel.md) · [Notebooks guide](../manual/tils-notebook.md)

Removes what is left behind: kernels whose download or library is gone, and library folders that no kernel uses.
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

### Example 2: a kernel that lost its library

```bash
rm ~/.pluss/kernels/research/libpluss_all.dylib
```

```bash
pluss kernel clean
```

```text
These kernels cannot start, because what they run is gone:
  name       path
  research   ~/plussii   (library missing)
Nothing was removed: there is no one to ask. Run  pluss kernel clean --yes  to remove them without asking.
```

The command ends with exit code 1.

```bash
pluss kernel clean --yes
```

```text
These kernels cannot start, because what they run is gone:
  name       path
  research   ~/plussii   (library missing)
removed the kernel 'research'
deleted its shared library (~/.pluss/kernels/research)
```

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

[`pluss kernel list`](cli-kernel-list.md) · [`pluss kernel purge`](cli-kernel-purge.md)

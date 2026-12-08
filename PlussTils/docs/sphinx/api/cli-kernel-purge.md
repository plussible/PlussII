# pluss kernel purge

[Back to the command reference](cli.md) · [pluss kernel](cli-kernel.md) · [Notebooks guide](../manual/tils-notebook.md)

Removes every PlussII kernel, after listing them and asking. Kernels of other languages are not touched.

```text
pluss kernel purge [--yes]
```

## Examples

### Example 1: it asks first

Run where there is no one to answer, it removes nothing.

```bash
pluss kernel purge
```

```text
These PlussII kernels will be removed:
  name    path
  pluss   ~/plussii
Nothing was removed: there is no one to ask. Run  pluss kernel purge --yes  to remove them without asking.
```

The command ends with exit code 1.

```bash
pluss kernel list
```

```text
  name    path
  pluss   ~/plussii
```

### Example 2: removing them all

```bash
pluss kernel purge --yes
```

```text
These PlussII kernels will be removed:
  name    path
  pluss   ~/plussii
removed the kernel 'pluss'
deleted its shared library (~/.pluss/kernels/pluss)
```

```bash
pluss kernel list
```

```text
No PlussII kernel is installed. Run  pluss kernel install  (add a name to choose one: pluss kernel install my_env).
```

### Example 3: when there is nothing

```bash
pluss kernel purge --yes
```

```text
No PlussII kernel is installed: nothing to remove.
```

## See also

[`pluss kernel remove`](cli-kernel-remove.md) · [`pluss kernel install`](cli-kernel-install.md)

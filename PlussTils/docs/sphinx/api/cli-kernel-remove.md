# pluss kernel remove

[Back to the command reference](cli.md) · [pluss kernel](cli-kernel.md) · [Notebooks guide](../manual/tils-notebook.md)

Unregisters the kernels named and deletes the libraries built for them. The download and your notebooks are not
touched.

```text
pluss kernel remove name [name ...]
```

Every name is checked first: if one is not installed, nothing is removed.

## Examples

### Example 1: one unknown name removes nothing

```bash
pluss kernel remove reports nowhere
```

```text
No PlussII kernel is called 'nowhere' (installed: pluss, reports, research). Nothing was removed.
```

The command ends with exit code 1.

```bash
pluss kernel list
```

```text
  name       path
  pluss      ~/plussii
  reports    ~/plussii
  research   ~/plussii
```

### Example 2: one kernel

```bash
pluss kernel remove reports
```

```text
removed the kernel 'reports'
deleted its shared library (~/.pluss/kernels/reports)
```

### Example 3: several at once

```bash
pluss kernel remove pluss research
```

```text
removed the kernel 'pluss'
deleted its shared library (~/.pluss/kernels/pluss)
removed the kernel 'research'
deleted its shared library (~/.pluss/kernels/research)
```

```bash
pluss kernel list
```

```text
No PlussII kernel is installed. Run  pluss kernel install  (add a name to choose one: pluss kernel install my_env).
```

## See also

[`pluss kernel purge`](cli-kernel-purge.md) · [`pluss kernel clean`](cli-kernel-clean.md)

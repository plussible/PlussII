# pluss kernel list

[Back to the command reference](cli.md) · [pluss kernel](cli-kernel.md) · [Notebooks guide](../manual/tils-notebook.md)

Lists the PlussII kernels: each one's name and the download it runs from. A kernel that can no longer start is marked.

```text
pluss kernel list
```

## Examples

### Example 1: the installed kernels

```bash
pluss kernel list
```

```text
  name       path
  pluss      ~/plussii
  reports    ~/plussii
  research   ~/plussii
```

### Example 2: a kernel that cannot start

Here the library of one kernel has been deleted by hand.

```bash
mv ~/.pluss/kernels/reports/libpluss_all.dylib ~/reports.saved
```

```bash
pluss kernel list
```

```text
  name       path
  pluss      ~/plussii
  reports    ~/plussii   (library missing)
  research   ~/plussii
```

```bash
mv ~/reports.saved ~/.pluss/kernels/reports/libpluss_all.dylib
```

### Example 3: using the list in a script

The first column after the heading is the name.

```bash
pluss kernel list | awk 'NR > 1 { print $1 }'
```

```text
pluss
reports
research
```

## See also

[`pluss kernel clean`](cli-kernel-clean.md) · [`pluss kernel remove`](cli-kernel-remove.md)

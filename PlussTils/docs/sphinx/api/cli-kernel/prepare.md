# pluss kernel prepare

[Back to the command reference](../cli.md) · [pluss kernel](../cli-kernel.md) · [Notebooks guide](../../manual/tils-notebook.md)

Makes what the notebook kernels need from the download in use, so that no kernel waits for it when it starts. A kernel
that follows the download `pluss setup` chose builds a shared library and the notebook engine for that download the first
time it starts on it; this command does that ahead of time. [`pluss update`](../cli-update.md) runs it after installing.

```text
pluss kernel prepare
```

It takes no options. It also puts the program the kernels start with in `~/.pluss/kernel`. It does nothing, and says nothing, when no kernel follows the download in use or when Jupyter's
Python packages are not installed.

## Examples

### Example 1: after setting up a newer download

The kernel `research` follows the download in use. After `pluss setup` from the newer download, `prepare` builds what that
download needs.

```bash
pluss kernel prepare
```

```text
PlussII: preparing the notebook library for 0.0.7 transient (once for this download)
Your 1 notebook kernel follows 0.0.7 transient; no kernel needs to be made again.
```

### Example 2: run again

Nothing is built a second time.

```bash
pluss kernel prepare
```

```text
Your 1 notebook kernel follows 0.0.7 transient; no kernel needs to be made again.
```

### Example 3: no kernel installed

Nothing is printed, and the command ends with exit code 0.

```bash
pluss kernel prepare
```

## See also

[`pluss kernel install`](install.md) · [`pluss kernel check`](check.md) · [`pluss update`](../cli-update.md)

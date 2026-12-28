# pluss kernel check

[Back to the command reference](../cli.md) · [pluss kernel](../cli-kernel.md) · [Notebooks guide](../../manual/tils-notebook.md)

Says whether a kernel can start and whether the editor is set up for it, and what to do about anything that is not.

```text
pluss kernel check [--name name] [--fix] [notebook.ipynb ...]
```

| Option | Meaning |
|---|---|
| `--name name` | which kernel; `pluss` when left out |
| `notebook.ipynb ...` | also look in these notebooks for cell tags an earlier kernel left behind |
| `--fix` | add the editor setting and extension and clean the notebooks named, keeping a copy of every file changed (the original is saved beside it) |

Without `--fix` nothing is changed.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | everything is fine |
| `1` | there is something to fix |

## Examples

### Example 1: the default kernel

```bash
pluss kernel check
```

```text
PlussII notebook kernel 'pluss'

  [ok]   the kernel 'pluss' is installed (~/Library/Jupyter/kernels/pluss)
  [ok]   it follows the download you are running (~/plussii)
  [ok]   it declares the language 'cpp', the name editors ask for completions under
  [ok]   clang-repl works with the SDK /Library/Developer/CommandLineTools/SDKs/MacOSX26.sdk
  [ok]   the shared library for this download is built (~/.pluss/libs/37eb1e5948a079c9)
  [ok]   the notebook engine is built (a cell that throws keeps the variables of earlier cells)
  [FAIL] VS Code does not have the PlussII Notebook extension, so errors are only reported when a cell runs
         run  pluss kernel check --fix  to install it, then reload the window
  [FAIL] Code does not ask the kernel for completions: jupyter.completionTriggerCharacters has no 'cpp' entry
         run  pluss kernel check --fix  to add it, then reload the window

2 thing(s) to fix.
```

The command ends with exit code 1.

### Example 2: a name that is not installed

```bash
pluss kernel check --name nowhere
```

```text
PlussII notebook kernel 'nowhere'

  [FAIL] no PlussII kernel is called 'nowhere' (installed: pluss, reports, research)
         run  pluss kernel install nowhere
  [FAIL] VS Code does not have the PlussII Notebook extension, so errors are only reported when a cell runs
         run  pluss kernel check --fix  to install it, then reload the window
  [FAIL] Code does not ask the kernel for completions: jupyter.completionTriggerCharacters has no 'cpp' entry
         run  pluss kernel check --fix  to add it, then reload the window

3 thing(s) to fix.
```

The command ends with exit code 1.

### Example 3: looking into a notebook

A cell tagged with an old language name is skipped by some editors. The check finds it.

`old.ipynb`:

```json
{"cells": [{"cell_type": "code", "metadata": {"vscode": {"languageId": "pluss"}}, "source": ["1 + 1"], "outputs": [], "execution_count": null}],
 "metadata": {}, "nbformat": 4, "nbformat_minor": 5}
```

```bash
pluss kernel check old.ipynb
```

```text
PlussII notebook kernel 'pluss'

  [ok]   the kernel 'pluss' is installed (~/Library/Jupyter/kernels/pluss)
  [ok]   it follows the download you are running (~/plussii)
  [ok]   it declares the language 'cpp', the name editors ask for completions under
  [ok]   clang-repl works with the SDK /Library/Developer/CommandLineTools/SDKs/MacOSX26.sdk
  [ok]   the shared library for this download is built (~/.pluss/libs/37eb1e5948a079c9)
  [ok]   the notebook engine is built (a cell that throws keeps the variables of earlier cells)
  [FAIL] VS Code does not have the PlussII Notebook extension, so errors are only reported when a cell runs
         run  pluss kernel check --fix  to install it, then reload the window
  [FAIL] Code does not ask the kernel for completions: jupyter.completionTriggerCharacters has no 'cpp' entry
         run  pluss kernel check --fix  to add it, then reload the window
  [ok]   old.ipynb has no language tags from an older kernel

2 thing(s) to fix.
```

The command ends with exit code 1.

## See also

[`pluss kernel install`](install.md) · [`pluss doctor`](../cli-doctor.md)

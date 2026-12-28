# pluss kernel

[Back to the command reference](cli.md) · [Notebooks guide](../manual/tils-notebook.md)

A notebook kernel lets Jupyter and VS Code run C++ cells that use PlussII. The `pluss kernel` commands install kernels
and look after them. You can have several, each under its own name. A kernel follows the download that `pluss setup` chose, so a newer download needs no new kernel. Available on macOS and Linux.

| Command | What it does |
|---|---|
| [`pluss kernel install [name]`](cli-kernel/install.md) | registers a kernel |
| [`pluss kernel check`](cli-kernel/check.md) | says what is wrong with one, and can put the editor right |
| [`pluss kernel list`](cli-kernel/list.md) | the installed kernels |
| [`pluss kernel rename old new`](cli-kernel/rename.md) | gives one another name |
| [`pluss kernel remove name ...`](cli-kernel/remove.md) | removes the ones named |
| [`pluss kernel clean`](cli-kernel/clean.md) | removes what can no longer start |
| [`pluss kernel prepare`](cli-kernel/prepare.md) | makes what the kernels need from the download in use |
| [`pluss kernel purge`](cli-kernel/purge.md) | removes them all |

## Examples

### Example 1: install a kernel and list them

```bash
pluss kernel install research
```

```text
PlussII: preparing the notebook library for 0.0.7 transient (once for this download)
the notebook library for this download is ready (~/.pluss/libs/37eb1e5948a079c9/libpluss_all.dylib)
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'research' at ~/Library/Jupyter/kernels/research
It follows the download `pluss setup` chose (a newer download needs no new kernel).
Open Jupyter or VS Code and pick the kernel 'research'.

PlussII notebook kernel 'research'

  [ok]   the kernel 'research' is installed (~/Library/Jupyter/kernels/research)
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

```bash
pluss kernel list
```

```text
  name       path
  pluss      ~/plussii
  reports    ~/plussii
  research   ~/plussii
```

Then open a notebook and choose the kernel `research`.

### Example 2: rename one, then remove it

```bash
pluss kernel rename research finance
```

```text
renamed the kernel 'research' to 'finance'
A notebook that used 'research' asks for its kernel when it is opened again: pick 'finance'.
```

```bash
pluss kernel remove reports
```

```text
removed the kernel 'reports'
```

### Example 3: remove what can no longer start

A kernel whose library or download is gone cannot start. `clean --yes` removes such kernels without asking.

```bash
pluss kernel clean --yes
```

```text
These library folders belong to no kernel:
  ~/.pluss/kernels/old-experiment
deleted ~/.pluss/kernels/old-experiment
```

```{toctree}
:maxdepth: 1
:hidden:

cli-kernel/install
cli-kernel/check
cli-kernel/list
cli-kernel/rename
cli-kernel/remove
cli-kernel/clean
cli-kernel/prepare
cli-kernel/purge
```

The kernel commands need Python 3 with `jupyter_client` and `clang-repl`; the environment variable `PLUSS_PYTHON` picks which Python is used.

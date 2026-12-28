# pluss kernel install

[Back to the command reference](../cli.md) · [pluss kernel](../cli-kernel.md) · [Notebooks guide](../../manual/tils-notebook.md)

Registers a C++ notebook kernel that runs PlussII, so a notebook can use it like any other language.

To put the libraries of a project where other projects find them, see [`pluss install`](../cli-install.md).

```text
pluss kernel install [name] [--pin] [--clang-repl path] [--sysroot path] [--extra-flags flags] [--yes]
```

| Option | Meaning |
|---|---|
| `name` | what the kernel is called and shown as; `pluss` when left out, lower-cased. Different names keep kernels side by side. `--name name` is the same |
| `--name name` | the same as giving `name` |
| `--pin` | keep this kernel on this download, whatever `pluss setup` chooses later |
| `--clang-repl path` | which `clang-repl` runs the cells, when it is not found by itself |
| `--sysroot path` | the system SDK to compile against (macOS), when `clang-repl` cannot read the default one |
| `--extra-flags flags` | extra compiler flags for the kernel |
| `--yes` | also add the editor setting and extension, without asking |

It needs Python 3 with `ipykernel` and `jupyter_client` (`PLUSS_PYTHON` chooses the Python), and `clang-repl` from LLVM.
A kernel **follows** the download that `pluss setup` chose: nothing in it names a folder, so when a newer download is set
up (by `pluss update` or by running its `setup`) the kernel runs the new one the next time it starts, with no new kernel
to make. Installing builds the shared library for that download into `~/.pluss/libs`, which takes a while the first time;
every kernel that follows the same download shares it. The first start on another download says so in the kernel's
banner. `--pin` keeps a kernel on one download, for work that must not change. The install ends with the same checks as
[`pluss kernel check`](check.md). Available on macOS and Linux.

## Examples

### Example 1: the first kernel

The output is from a Mac whose editor is not set up yet, which the last two lines of the check say.

```bash
pluss kernel install
```

```text
PlussII: preparing the notebook library for 0.0.7 transient (once for this download)
the notebook library for this download is ready (~/.pluss/libs/37eb1e5948a079c9/libpluss_all.dylib)
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'pluss' at ~/Library/Jupyter/kernels/pluss
It follows the download `pluss setup` chose (a newer download needs no new kernel).
Open Jupyter or VS Code and pick the kernel 'pluss'.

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

### Example 2: a kernel with a name of its own

A second kernel sits beside the first and follows the same download. Use one per piece of work.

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

### Example 3: keeping an earlier version available

Installing from another download under another name keeps both. Here a third is added, then all three are listed.

```bash
pluss kernel install reports
```

```text
PlussII: preparing the notebook library for 0.0.7 transient (once for this download)
the notebook library for this download is ready (~/.pluss/libs/37eb1e5948a079c9/libpluss_all.dylib)
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'reports' at ~/Library/Jupyter/kernels/reports
It follows the download `pluss setup` chose (a newer download needs no new kernel).
Open Jupyter or VS Code and pick the kernel 'reports'.

PlussII notebook kernel 'reports'

  [ok]   the kernel 'reports' is installed (~/Library/Jupyter/kernels/reports)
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

### Example 4: keep a kernel on one download

`--pin` ties the kernel to the download it is installed from. A finished analysis can keep running on the download it was
written for while the other kernels follow newer ones. The check says "kept on", where a following kernel says "follows".

```bash
pluss kernel install frozen --pin
```

```text
PlussII: preparing the notebook library for 0.0.7 transient (once for this download)
the notebook library for this download is ready (~/.pluss/libs/37eb1e5948a079c9/libpluss_all.dylib)
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'frozen' at ~/Library/Jupyter/kernels/frozen
It stays on this download.
Open Jupyter or VS Code and pick the kernel 'frozen'.

PlussII notebook kernel 'frozen'

  [ok]   the kernel 'frozen' is installed (~/Library/Jupyter/kernels/frozen)
  [ok]   it is kept on the download you are running (~/plussii)
  [ok]   it declares the language 'cpp', the name editors ask for completions under
  [ok]   clang-repl works with the SDK /Library/Developer/CommandLineTools/SDKs/MacOSX26.sdk
  [ok]   the shared library for this download is built (~/.pluss/libs/37eb1e5948a079c9)
  [ok]   the notebook engine is built (a cell that throws keeps the variables of earlier cells)
  [ok]   the PlussII Notebook extension is installed in VS Code
  [ok]   Code asks the kernel for completions (jupyter.completionTriggerCharacters has the 'cpp' entry)

Everything looks right.
```

## See also

[`pluss kernel check`](check.md) · [`pluss kernel list`](list.md)

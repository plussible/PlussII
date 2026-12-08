# pluss kernel install

[Back to the command reference](cli.md) · [pluss kernel](cli-kernel.md) · [Notebooks guide](../manual/tils-notebook.md)

Registers a C++ notebook kernel that runs PlussII, so a notebook can use it like any other language.

```text
pluss kernel install [name] [--clang-repl path] [--sysroot path] [--yes]
```

| Option | Meaning |
|---|---|
| `name` | what the kernel is called and shown as; `pluss` when left out |
| `--clang-repl path` | which `clang-repl` runs the cells, when it is not found by itself |
| `--sysroot path` | the system SDK to compile against (macOS) |
| `--yes` | also add the editor setting and extension, without asking |

It needs Python 3 with `ipykernel` and `jupyter_client` (`PLUSS_PYTHON` chooses the Python), and `clang-repl` from LLVM.
Installing builds one shared library for the kernel, which takes a while the first time. The install ends with the same
checks as [`pluss kernel check`](cli-kernel-check.md). Available on macOS and Linux.

## Examples

### Example 1: the first kernel

The output is from a Mac whose editor is not set up yet, which the last two lines of the check say.

```bash
pluss kernel install
```

```text
wrote ~/.pluss/kernels/pluss/libpluss_all.dylib
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'pluss' at ~/Library/Jupyter/kernels/pluss
Open Jupyter or VS Code and pick the kernel 'pluss'.

PlussII notebook kernel 'pluss'

  [ok]   the kernel 'pluss' is installed (~/Library/Jupyter/kernels/pluss)
  [ok]   it belongs to the download you are running (~/plussii)
  [ok]   it declares the language 'cpp', the name editors ask for completions under
  [ok]   clang-repl works with the SDK /Library/Developer/CommandLineTools/SDKs/MacOSX26.sdk
  [ok]   the notebook engine is built (a cell that throws keeps the variables of earlier cells)
  [ok]   the shared library is built (~/.pluss/kernels/pluss/libpluss_all.dylib)
  [FAIL] VS Code does not have the PlussII Notebook extension, so errors are only reported when a cell runs
         run  pluss kernel check --fix  to install it, then reload the window
  [FAIL] Code does not ask the kernel for completions: jupyter.completionTriggerCharacters has no 'cpp' entry
         run  pluss kernel check --fix  to add it, then reload the window

2 thing(s) to fix.
```

### Example 2: a kernel with a name of its own

A second kernel sits beside the first, with its own library. Use one per download or per piece of work.

```bash
pluss kernel install research
```

```text
wrote ~/.pluss/kernels/research/libpluss_all.dylib
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'research' at ~/Library/Jupyter/kernels/research
Open Jupyter or VS Code and pick the kernel 'research'.

PlussII notebook kernel 'research'

  [ok]   the kernel 'research' is installed (~/Library/Jupyter/kernels/research)
  [ok]   it belongs to the download you are running (~/plussii)
  [ok]   it declares the language 'cpp', the name editors ask for completions under
  [ok]   clang-repl works with the SDK /Library/Developer/CommandLineTools/SDKs/MacOSX26.sdk
  [ok]   the notebook engine is built (a cell that throws keeps the variables of earlier cells)
  [ok]   the shared library is built (~/.pluss/kernels/research/libpluss_all.dylib)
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
wrote ~/.pluss/kernels/reports/libpluss_all.dylib
built the notebook engine (a cell that throws keeps the variables of earlier cells)
installed the kernel 'reports' at ~/Library/Jupyter/kernels/reports
Open Jupyter or VS Code and pick the kernel 'reports'.

PlussII notebook kernel 'reports'

  [ok]   the kernel 'reports' is installed (~/Library/Jupyter/kernels/reports)
  [ok]   it belongs to the download you are running (~/plussii)
  [ok]   it declares the language 'cpp', the name editors ask for completions under
  [ok]   clang-repl works with the SDK /Library/Developer/CommandLineTools/SDKs/MacOSX26.sdk
  [ok]   the notebook engine is built (a cell that throws keeps the variables of earlier cells)
  [ok]   the shared library is built (~/.pluss/kernels/reports/libpluss_all.dylib)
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

## See also

[`pluss kernel check`](cli-kernel-check.md) · [`pluss kernel list`](cli-kernel-list.md)

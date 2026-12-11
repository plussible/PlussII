# Contributing to PlussII

Thank you for helping improve the PlussII C++ technical computing ecosystem. Contributions to code, documentation, examples, and issue reports are welcome.

## Before you start

- Search [existing issues](https://github.com/plussible/PlussII/issues) before opening a new one.
- For a bug, include a minimal reproduction, expected and actual behavior, operating system, compiler, and CMake version. If your `pluss` command has `pluss chronicle`, run it after the failure and attach its page: it says what failed, where, and where to begin, and it never leaves your machine unless you send it.
- For a substantial feature or public API change, open an issue first so the design can be discussed before implementation.

## Make a focused change

1. Fork the repository and create a branch from `main`.
2. Keep the change focused. Add or update documentation when user-visible behavior changes.
3. Configure and build with CMake 3.28 or newer and a C++20 compiler. On macOS and Linux, start with:

   ```sh
   cmake --preset core
   cmake --build --preset core
   ```

   On Windows, follow the ClangCL and vcpkg source-build commands on the
   [download page](https://plussible.org/download), selecting Windows and
   “Build from source.”

4. Run the tests relevant to the code you changed. If you add a test target, build and run it explicitly; include the exact commands in your pull request.
5. Open a pull request against `main`. Describe the problem, your solution, platforms checked, and any limitations. Address review feedback in the pull request.

The [installation guide](docs/sphinx/installation.md) covers optional dependencies and source builds. The source is available under the [BSD 3-Clause License](LICENSE).

## Project conventions

- **Rebase on the latest `main`** before you open a pull request, and keep the change small and focused. One piece per commit makes review quick.
- **Do not commit generated output.** Build folders (`build*`, `build_cpp_env`), Sphinx output (`_build`, `.doctrees`), compiled binaries and LaTeX by-products stay out of git. Regenerate them; do not edit them by hand. Do not commit machine-specific paths either; `python3 tools/check_public_tree.py` checks for both.
- **Names follow one rule.** Free functions live in the lowercase namespaces (`pluss::series`, `pluss::timeline`, `pluss::duration`, `pluss::note`, `pluss::loader`); the capitalised types, such as `Series`, hold methods. Public method and function names are one or two words in `snake_case`.
- **Docs keep the standards.** Run `python3 tools/docs_lint_types.py --check` (it must report 0 hits) and, for the PlussMa reference, `python3 PlussMa/docs/apiref.py lint` before you push documentation.
- **A change to a shared name changes its callers and docs in the same pull request.** Rename a function, move it, or remove it only with every call site, example and documentation page updated together, and add the change to `docs/releases/transient.md` under "Names that changed".

## Where to help

- [`HELP_WANTED.md`](HELP_WANTED.md) lists scoped tasks that need outside hands, such as GPU testing and formula review.
- [`PROJECT_STATUS.md`](PROJECT_STATUS.md) says what is verified today and what is not, so you know where the rough edges are.
- Please read the [Code of Conduct](CODE_OF_CONDUCT.md). Security problems go through [`SECURITY.md`](SECURITY.md), not a public issue.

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

4. Run the tests relevant to the code you changed. If you add a test target, build and run it explicitly; include the exact commands and results in your pull request.
5. Before requesting review, run the contribution check from the repository root:

   ```sh
   python3 tools/check_contribution.py --base origin/main --pr-body /path/to/pr-description.md
   ```

   Use `python3 tools/check_contribution.py` while working if you have not written the PR description yet. The script reports file and line numbers for local paths, explains documentation violations, checks whitespace and the PR evidence fields, and exits nonzero when it finds a problem. `--full` also scans the entire tracked tree and all published documentation. Run it again after fixing its errors.
6. Open a pull request against `main`. Describe the problem, your solution, platforms checked, and any limitations. Address review feedback in the pull request.

The [installation guide](docs/sphinx/installation.md) covers optional dependencies and source builds. The source is available under the [BSD 3-Clause License](LICENSE).

## AI assisted contributions

AI tools are welcome for writing code, tests, documentation, examples, and for investigating bugs. You may use an agent to work through a substantial change. The same review standard applies regardless of how the work was produced.

- **Own the change.** A person submitting the pull request must review its diff, understand the affected behavior and related code, and be able to explain the design and respond to review. An agent may prepare a pull request, but a human contributor must take responsibility for it before requesting review.
- **Disclose the assistance.** In the pull request, name the tools used and briefly say what they did, such as implementation, test generation, documentation, or review. Identify any substantial AI generated text or code. A short, factual summary is enough; prompts and transcripts are not required.
- **Show evidence.** Give the exact build, test, lint, or example commands you ran, their results, and the platforms checked. Mark checks that you could not run. For a bug fix, include a reproduction and a test that fails before the fix when practical. Check numerical results against a known answer or an independent method where appropriate.
- **Check the public API and the diff.** Confirm that names and signatures exist in the current source, examples compile where practical, errors and edge cases follow PlussII conventions, and generated code does not add unrelated changes or unnecessary complexity. Do not present an AI claim as a verified result without checking it.
- **Protect other people's work and data.** Submit only material you have the right to contribute under the project's license. Do not paste private data, secrets, local paths, or substantial third-party code into a pull request or an AI service without permission.
- **Speak for yourself in review.** You may use AI to help draft or translate a reply, but read it and make the final answer your own. If you include raw AI analysis for context, label it and explain what you concluded from it.

The checker verifies the parts that can be checked mechanically. It cannot prove that a person understood the change, that a numerical reference is independent, or that submitted material is licensed for contribution. The contributor must confirm those points and explain them when relevant.

Maintainers may ask for simpler code, stronger evidence, or a human explanation before merging. These requests apply equally to AI assisted and manually written contributions.

## Project conventions

- **Rebase on the latest `main`** before you open a pull request, and keep the change small and focused. One piece per commit makes review quick.
- **Do not commit generated output.** Build folders (`build*`, `build_cpp_env`), CTest `Testing/Temporary` output, Sphinx output (`_build`, `.doctrees`), compiled binaries and LaTeX by-products stay out of git. Regenerate them; do not edit them by hand. Do not commit machine-specific paths either; the contribution check scans for both.
- **Names follow one rule.** Free functions live in the lowercase namespaces (`pluss::series`, `pluss::timeline`, `pluss::duration`, `pluss::note`, `pluss::loader`); the capitalised types, such as `Series`, hold methods. Public method and function names are one or two words in `snake_case`.
- **Docs keep the standards.** The contribution check runs `tools/docs_lint_types.py` on changed published pages and `PlussMa/docs/apiref.py lint` when PlussMa documentation changes. Its `--full` mode checks all published pages. A successful type lint reports 0 hits.
- **Benchmark evidence has one home.** Put each measured `*_BENCHMARKING.md` report in [`Benchmarks/`](Benchmarks/README.md), in the folder named for its space (`Benchmarks/PlussQit/`, `Benchmarks/PlussMic/` and so on), and list it in that index. The runner and its raw results stay in that space's `benchmarks/` directory, and the report links to them. Follow [Testing](Testing/README.md) for the required workload and environment details.
- **A change to a shared name changes its callers and docs in the same pull request.** Rename a function, move it, or remove it only with every call site, example and documentation page updated together, and add the change to `docs/releases/transient.md` under "Names that changed".

## Where to help

- [`HELP_WANTED.md`](HELP_WANTED.md) lists scoped tasks that need outside hands, such as GPU testing and formula review.
- [`PROJECT_STATUS.md`](PROJECT_STATUS.md) says what is verified today and what is not, so you know where the rough edges are.
- Please read the [Code of Conduct](CODE_OF_CONDUCT.md). Security problems go through [`SECURITY.md`](SECURITY.md), not a public issue.

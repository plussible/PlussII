# pluss Command Reference

[Back to PlussTils API Reference](../api_reference.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss` is the command in the `bin` folder of a PlussII download. It builds and runs your C++ programs and projects with
your compiler, packages them, and manages notebook kernels. Each page below has its usage, its options and worked
examples with what each command printed. The [guide](../manual/tils-cli.md) explains how the pieces fit together.

In the examples, `~/plussii` is the download and `~/` followed by another name is the folder the commands were run in.
Version numbers, paths and compiler names will be those of your own machine.

## Programs and projects

| Command | What it does | Page |
|---|---|---|
| `pluss run` | builds a program and runs it | [run](cli-run.md) |
| `pluss build` | builds without running | [build](cli-build.md) |
| `pluss test` | builds and runs the tests of a project | [test](cli-test.md) |
| `pluss check` | builds and lists the errors | [check](cli-check.md) |
| `pluss update` | installs the newest release and makes `pluss` run it | [update](cli-update.md) |
| `pluss doc` | prints the documentation of a method or a type | [doc](cli-doc.md) |
| `pluss ask` | finds current documentation and optionally asks your configured model | [ask](cli-ask.md) |
| `pluss chronicle` | explains the last failure: what, where, and where to begin | [chronicle](cli-chronicle.md) |
| `pluss new` | starts a project in a new folder | [new](cli-new.md) |
| `pluss find` | shows what `pluss` works out about an installed library, and from which files | [find](cli-find.md) |
| `pluss init` | writes the project file a folder's layout stands for | [init](cli-init.md) |
| `pluss package` | lays out and zips a download of your own | [package](cli-package.md) |
| `pluss install` | puts a project's libraries and headers in a folder other projects use | [install](cli-install.md) |
| `pluss cache` | lists the build cache, and removes the build folders not used for a while | [cache](cli-cache.md) |
| `plussmap.toml` | the project file | [plussmap.toml](cli-project-file.md) |
| in `plussmap.toml` | other projects, commits and archives as dependencies | [source from elsewhere](cli-dependencies.md) |
| in `plussmap.toml` | options that follow what the machine has | [feature checks](cli-checks.md) |
| `--platform` | building for another machine | [other machines](cli-platforms.md) |

## Your machine

| Command | What it does | Page |
|---|---|---|
| `pluss setup` | makes `pluss` a command in every terminal | [setup](cli-setup.md) |
| `pluss doctor` | checks that this machine can build | [doctor](cli-doctor.md) |
| `pluss version` | the version | [version](cli-version.md) |
| `pluss help` | the list of commands, and one command in full | [help](cli-help.md) |
| `pluss help environment` | the variables `pluss` reads | [environment variables](cli-environment.md) |

## Notebooks

| Command | What it does | Page |
|---|---|---|
| `pluss kernel ...` | installs and looks after C++ notebook kernels | [kernel](cli-kernel.md) |

```{toctree}
:maxdepth: 2
:hidden:

cli-run
cli-build
cli-test
cli-check
cli-update
cli-doc
cli-ask
cli-chronicle
cli-new
cli-init
cli-find
cli-package
cli-install
cli-cache
cli-project-file
cli-dependencies
cli-checks
cli-platforms
cli-setup
cli-doctor
cli-version
cli-help
cli-environment
cli-kernel
```

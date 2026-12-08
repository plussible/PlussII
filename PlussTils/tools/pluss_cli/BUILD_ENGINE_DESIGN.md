# Pluss build engine design

## Current implementation

Nothing below uses CMake, on macOS, Linux or Windows (`tools/check_pluss_build.py`, run on all three by the
`pluss build check` workflow).

**Programs** (`native_build.h`). The download's exported target files (`lib/cmake`) are read for definitions, include
folders, link order, frameworks and bundled libraries; `<pluss/pluss.h>` is precompiled once per profile; each source is
compiled only when it or a header it includes changed (full compiler dependency files, content digests for the user's
files, time and size for library and system headers); all programs named are compiled in parallel and linked. The identity
of a build covers the compiler's version, the flags and the download's libraries. `--clean`, `--jobs`, `CXX`, `CXXFLAGS`
and `LDFLAGS` are honoured. A download that links something the reader does not know is refused with its name and built
with CMake instead; so are `PLUSS_USE_CMAKE` and `PLUSS_CMAKE_ARGS`. On Windows the compiler is `clang++` for the
Microsoft runtime, with the Visual Studio C++ build tools.

**Projects** (`project_file.h`, `project_build.h`). `pluss.toml` declares executables, static and shared libraries,
tests, generators (a template or a command given as a list of words), external dependencies (link words or pkg-config with
a version), per-platform additions and profiles. The reader is strict: unknown keys, missing targets, cycles and patterns
that match nothing are reported with their line before anything runs. Steps are scheduled longest remaining chain first,
using the times of the last build. The build folder holds `bin/`, `lib/`, generated files and `compile_commands.json`.

**What makes an incremental build safe.** A record lists every input of an output. Library and system headers are listed
once, in a set shared by all the records that use them. Before work starts the old record is removed and the file system's
time is noted, so an interrupted run cannot leave an old record beside a new file, and an input saved while the work ran
is treated as changed.

**Existing CMake projects** (a folder with `CMakeLists.txt` and no `pluss.toml`) still run through the installed CMake,
using its file API to find targets and artifacts. This is a compatibility bridge.

**PlussII itself.** The repository's `pluss.toml` is maintained by hand, beside the CMake files: the libraries, the
`pluss` command, the code generators, the tests and the examples. `pluss package` makes the release downloads from its
`[package]` table, writing both `share/pluss/sdk.txt` (what `pluss` reads on the user's machine) and the CMake package
files (for CMake users). Third-party libraries come ready-made from the pack named in `[pack]`, built by the
"dependency pack" workflow; they are themselves CMake projects, compiled there once. A first `pluss` is compiled from
source with `tools/bootstrap_pluss.py`.

**Not done.** CUDA sources. A newly added header that shadows one already used is not noticed until the source changes.
`pluss_vision` is not in `pluss.toml` yet.

## Product contract

`pluss run` is the one-command path from a C++ program or a project directory to
an executable. `pluss build` builds libraries and executables; `pluss test` runs
declared tests. A library has no program to run, so `pluss run` must name an
executable target when a project has more than one, and diagnose a project with
none. All commands must preserve compiler and linker diagnostics.

The PlussII archive supplies the Pluss command, its build metadata, and the
PlussII libraries. A C++ toolchain and any native dependencies selected by the
project remain necessary. The user does not install or invoke CMake for native
Pluss projects.

For an individual source file, the command may infer local implementation files
from included headers as it does today. For a production project, source files
alone cannot identify generated files, target boundaries, build order, compiler
definitions, third-party libraries, or platform variants. Such projects need a
declarative Pluss project file. The file must support:

- Executables, static and shared libraries, tests, and named targets.
- Explicit and globbed sources, public/private include directories, definitions,
  compiler and linker options, and transitive target dependencies.
- Build-time tools with declared inputs and outputs, so generated sources enter
  the dependency graph correctly.
- Native dependencies with version and platform constraints, and a relocatable
  description of the PlussII distribution's own link dependencies.
- Per-platform configuration, C++ language version, Debug and Release profiles,
  and target arguments and working directory.
- An explicit extension for uncommon toolchain or platform steps, with no
  implicit execution of shell text in a manifest.

## Engine

The planner validates the entire target graph before running a command. It
detects missing inputs, ambiguous globs, unknown targets, and dependency cycles
with errors that name the responsible target. It records the toolchain identity,
resolved flags, environment inputs, source and header dependencies, generated
outputs, and link inputs in the cache key. Compilation runs concurrently up to
the configured job limit; linking and generators follow the graph's order.

The build cache is relocatable and scoped by project, toolchain, profile,
architecture, target, and PlussII distribution. Writes are atomic and guarded
by an operating-system lock. Unchanged inputs do not recompile or relink.
Changing a header, compiler flag, library, generated input, or dependency
rebuilds precisely the affected targets. Generated files and intermediate
objects stay outside source directories.

## Release gates

1. A source-only program runs from a clean PlussII archive with `cmake` absent
   from `PATH`, on macOS, Linux, and Windows.
2. A multi-target project covers local and external libraries, generated code,
   platform-specific sources, tests, and installation, on all three systems.
3. PlussII itself configures, builds, tests, and stages a distribution using
   native Pluss build rules. Compare the produced public headers and libraries
   with the existing release process.
4. A large independent project with generated code and native dependencies
   builds from a declared Pluss project file. Existing CMake files alone are
   not a native Pluss project specification.
5. Clean, warm, and one-file rebuild times are measured against the existing
   workflow. Tests cover concurrent commands, interruption, bad manifests,
   missing dependencies, moved archives, and paths containing spaces.

The interface can support projects of any size **when their build graph is
declared**, but no implementation can guarantee that every existing repository
builds correctly from source discovery alone. That is a product boundary, not
an optimization left for later.

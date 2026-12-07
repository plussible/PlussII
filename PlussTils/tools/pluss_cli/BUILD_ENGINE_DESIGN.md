# Pluss build engine design

## Current implementation

**Programs are built without CMake (macOS, Linux).** `native_build.h` reads the download's exported target files
(`lib/cmake`) for definitions, include folders, link order, frameworks and bundled libraries; precompiles
`<pluss/pluss.h>` once per profile; compiles each source only when it or a header it includes changed (full compiler
dependency files, content digests for the user's files, time and size for library and system headers); compiles in
parallel across all programs named; and links. The identity of a build covers the compiler's version, the flags and the
download's libraries. `--clean`, `--jobs`, `CXX`, `CXXFLAGS`, `LDFLAGS` are honoured. A download that links something
the reader does not know is refused with its name and built with CMake instead; so are Windows, `PLUSS_USE_CMAKE` and
`PLUSS_CMAKE_ARGS`. This is release gate 1 for macOS; Linux is implemented and not yet verified, Windows is not done.
Not handled: a newly added header that shadows one already used is not noticed until the source changes.

**Project folders still go through CMake**, as follows.

The CLI now accepts `pluss run .`, `pluss run path/to/project --target app`,
and `pluss build . --target library` for projects with existing CMake build
rules. It uses CMake's file API to identify executable targets and their
artifacts, so it does not guess a binary path. A single executable is selected
automatically; multiple executables require `--target`. The project cache is
separate from the single-file cache and keyed by project, distribution, and
build type. The build is guarded by an operating-system file lock. This mode
still invokes an installed CMake and is a compatibility bridge, not the native
engine described below.

Locally verified on macOS: a generated Pluss project runs with no manual
configure or build command; a project with a Pluss-linked static library and
two executables selects and runs each target; an ambiguous run lists its
executable choices; the PlussII source repository builds its own CLI target.
Linux and Windows project-mode checks, full PlussII source staging, and the
native no-CMake path remain release gates.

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

The current command generates a temporary CMake project and invokes `cmake`.
That remains a compatibility path until the native engine passes the gates
below; it must not be silently described as a CMake-free build. An existing
CMake project can be run through a compatibility adapter, but doing so uses its
existing CMake rules. Porting that project to a native Pluss project file is
required to remove CMake internally.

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

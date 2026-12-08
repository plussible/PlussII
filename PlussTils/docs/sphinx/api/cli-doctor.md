# pluss doctor

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss doctor` checks that this machine can build against this download: it finds the compiler, compiles and links a
small program, runs it, and says what to fix if a step fails. Run it first on a new machine.

## Usage

```text
pluss doctor
```

The exit code is 0 when everything needed to run programs is in place. The test program prints the version, the
compiler, the system and the compute platforms it can use.

## Examples

The output below is from one Mac. Yours names your own compiler, system and platforms.

### Example 1: a machine that is ready

```bash
pluss doctor
```

```text
pluss 0.0.6 (development)

  [ok]   PlussII download: ~/plussii
  [ok]   C++ compiler: Apple clang version 21.0.0 (clang-2100.4.1.1)
  [ok]   a test program compiled and linked against this download
  [ok]   the test program ran

PlussII 0.0.6 (transient, Release)
compiler:  AppleClang 21.0.0
system:    macOS arm64
platforms: cpu, mps
sum:       6

Everything needed to run programs is in place.
CMake is not installed; it is needed only to run or build a project folder that has a CMakeLists.txt.
To check the notebook kernel and VS Code instead, run: pluss kernel check
```

### Example 2: a compiler that is not there

`CXX` chooses the compiler. A name that cannot be run is reported before anything is built.

```bash
CXX=/no/such/compiler pluss doctor
```

```text
pluss 0.0.6 (development)

  [ok]   PlussII download: ~/plussii
  [FAIL] building programs
         no C++ compiler: '/no/such/compiler' does not run (set CXX to one that does)
```

The command ends with exit code 1.

### Example 3: the program moved away from its download

`pluss` finds the headers and libraries from where it sits, so copying the file alone does not work. Use
[`pluss setup`](cli-setup.md), which points at the download instead.

```bash
./pluss-alone doctor
```

```text
pluss 0.0.6 (development)

  [FAIL] the PlussII download
         this program must stay in the bin folder of the extracted download (it looks for include/pluss/pluss.h beside it)
```

The command ends with exit code 1.

## See also

[`pluss setup`](cli-setup.md) · [`pluss check`](cli-check.md)

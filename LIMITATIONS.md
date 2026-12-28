# Known limitations

This page lists behaviour that is by design or comes from the hardware, and
that you might not expect. It is not a list of unfinished work: what is still
to be built or verified is in [`PROJECT_STATUS.md`](PROJECT_STATUS.md). If you
meet something that is not listed here, please open an issue.

## Results that differ between machines

- **Random streams are per device.** `rand`, `randn`, `randint` and
  `bernoulli` follow a different stream on the CPU, on Apple GPUs and on NVIDIA
  GPUs, as in other array libraries, so the same seed gives different numbers
  on different devices. Permutations (`randperm`, and the shuffles inside the
  models) are the same on every device and every platform for one seed.
- **Rounding differs between CPU and GPU.** A GPU adds numbers in parallel, so
  sums round differently from the CPU's one-by-one sums. Two choices that are
  equal in exact arithmetic (tied tree splits, k-means restarts that reach the
  same clusters) are treated as tied within rounding, but a choice that is
  tied up to rounding can still fall differently.
- **`sonic::time_stretch` can differ in phase between machines.** The
  magnitudes agree to Float32 rounding (about 5e-6 on values near 30), but the
  real and imaginary parts can differ where an input bin falls to a null (about
  1e-6 beside a peak near 30): the phase of such a bin is set by the last bits
  of the FFT, and a different FFT library or device rounds them differently.
  The effect is the size of the output magnitude there times that phase error.
  It is the conditioning of a phase vocoder, not a fault in one platform.
- **Float32 spectrograms are accurate to Float32 rounding.** On values up to
  about 1.7e3 the CPU and an NVIDIA GPU each lie within a few 1e-4 of the
  Float64 answer, a relative error near 2e-7, and differ from each other by
  about the same.
- **Apple GPUs (MPS) have no Float64.** Models follow the data's type, so data
  in Float32 trains in Float32 there and agrees with the CPU to Float32
  rounding, not exactly. `HashingEncoder` needs 64-bit integers; on MPS it
  makes one explicit round trip through the host.

## Where the work runs

- **DataFrame and PlussMic are CPU-only.** They hold types that are not
  `Series`. Data given to the lower layers (NodeJ, NodeK and similar) as a
  DataFrame is computed on the CPU. To use a GPU at those layers, extract the
  `Series`, place them on the device, and pass those. Lymph and Ice do this for
  you when you choose their GPU option.
- **Strict GPU mode.** With `PLUSS_CUDA_FORBID_CPU_MATERIALIZATION=1` a copy
  of data-sized arrays to the host is an error; single numbers and small lists
  (class values, leaf sums, one number per feature) are allowed.
- **Models saved by earlier builds.** The saved state of `QuantileMap`,
  `NeighborImputer` and `IterativeImputer` changed when they moved to `Series`,
  so files saved by an earlier build do not load.

## Building on Linux

- **Linux: you need GCC 11 or newer; 13 or newer is recommended.** The Linux downloads link with the C++ library of GCC 11 and newer (Ubuntu 22.04, Debian 12, Rocky 9, and Rocky 8 with `gcc-toolset-11` or newer). The stock `g++` of the Red Hat family 8 releases (GCC 8) cannot compile C++20: install `gcc-toolset-11` or newer (`scl enable gcc-toolset-13 bash`), or load a newer GCC module on a cluster. The Linux archives were replaced on 2026-12-27; an archive downloaded before then needed GCC 13, so download it again (the checksums in `SHA256SUMS.txt` are the new ones).

## The notebook

- **Linux: `std::async`, `std::call_once` and `thread_local` in a cell.** The
  system C++ library keeps a per-thread variable inside `std::async` and
  `std::call_once`, and the notebook's live-run engine (clang-repl) cannot run
  per-thread variables. A cell that uses them stops with a message that names
  the replacements, and the engine restarts, so the variables of earlier cells
  are gone and those cells run again. Use `pluss::tils::spawn`, `parfor` or
  `std::thread` in the cell, or put the code in a `.cpp` file under `src/` next
  to its header and call it from the cell. Programs built with `pluss build` or
  `pluss run` are not affected, and a Linux notebook runs everything else. This
  is something we are still working on.

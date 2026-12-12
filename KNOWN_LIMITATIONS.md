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
- **`audible::time_stretch` can differ in phase between machines.** The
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

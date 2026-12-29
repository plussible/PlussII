# Series against torch and numpy

Elementwise, reduction, cumulative, sort, matrix product and Fourier-transform workloads on `pluss::Series`, `torch::Tensor`
(python torch) and numpy, with the same operation, dtype (float32) and shape in each library. Every number is a median of
repeated calls after two warm-up calls; the whole comparison ran three times in one job on one node of the cluster and each
figure below is the median of the three runs, so every ratio divides two times from the same machine. Speed parity is not claimed: the tables show both wins and losses.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `39cae3f58` |
| Machine | Node `cn3` of the cluster: 2 x Intel Xeon 6760P (64 cores each, 128 cores, 256 hardware threads), Linux 4.18; the whole node was reserved for the job (`--exclusive`) |
| Build | `pluss` release build with the flags `pluss` sets itself (the compiler flags of the conda environment were cleared first), GCC 13.2.0, x86-64 baseline instruction set (no `-march`); CPU only; no vendor BLAS library is linked into this build (OpenBLAS was added afterwards, see the gaps below) |
| Python side | python 3.12 (conda env): numpy 2.2.2, torch 2.5.1 (128 intra-op threads, its default); Series threads: the library default, not changed |
| Load | Nothing else ran on the node (reserved with `--exclusive`); the load average was 0.4 before the first run. |

## Reproduce

Build `series_bench.cpp` as a program with `pluss` (a `[target.series_bench]` entry in `plussmap.toml` with `sources = ["PlussQit/benchmarks/series_bench.cpp"]`, then `tool/pluss build --release --target series_bench`), and run the comparison with the conda env first on `PATH`:

```bash
python3 PlussQit/benchmarks/series_bench.py <path to series_bench> --json series.json
```

`series_bench.cpp` times Series; `series_bench.py` times numpy and torch on the same workloads, runs the executable and prints
the table below; run it three times and take the median of each figure, as this report does (`--quick` runs two sizes with fewer repeats). The program checks `matmul` and `sort` on small inputs before
timing. Inputs are random normal float32 with a fixed seed per library; the generators differ, so values differ and only
shapes and dtypes match. Each call's result is read (first byte) so deferred work cannot be skipped. Sizes: 1 000, 100 000 and
10 000 000 elements for the 1-D operations; a 1000 x 1000 matrix for the row reductions (`n` shows 1 000 000 elements); square
matrices of side 64, 256 and 1024 for `matmul`; signals of 1 024, 65 536 and 1 048 576 samples for `fft`/`rfft` (the transform
is followed by `abs`). Repeats: 200 (n up to 100 000) or 20 for elementwise and reductions, 5 to 50 for sort, 10 to 100 for
matmul and fft.

Run it from a shell where `CXXFLAGS`, `CFLAGS` and `CPPFLAGS` are unset: the conda environment sets `-O2 -march=nocona` and `pluss` appends them after its own `-O3`, which builds the library without AVX or FMA.

Raw output (machine, the three runs, and the `-march=native` build): [`series_bench_linux_x86_64_2026-12-29.txt`](../../PlussQit/benchmarks/series_bench_linux_x86_64_2026-12-29.txt).

## Results (milliseconds; ratio below 1 means Series is faster)

**Performance: Series, torch and numpy on one node (float32, median of three runs)**

| op | n | numpy ms | torch ms | Series ms | Series / torch | Series / numpy |
|---|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.000481 | 0.001143 | 0.000766 | 0.67 | 1.59 |
| mul | 1000 | 0.000485 | 0.001113 | 0.000754 | 0.68 | 1.55 |
| exp | 1000 | 0.0008519 | 0.001326 | 0.003382 | 2.55 | 3.97 |
| sin | 1000 | 0.000965 | 0.00163 | 0.004042 | 2.48 | 4.19 |
| relu | 1000 | 0.000975 | 0.000968 | 0.000417 | 0.43 | 0.43 |
| where | 1000 | 0.001501 | 0.002203 | 0.002156 | 0.98 | 1.44 |
| sum | 1000 | 0.000994 | 0.001333 | 0.000605 | 0.45 | 0.61 |
| mean | 1000 | 0.003414 | 0.003168 | 0.000602 | 0.19 | 0.18 |
| std | 1000 | 0.009204 | 0.005104 | 0.005047 | 0.99 | 0.55 |
| cumsum | 1000 | 0.003622 | 0.001935 | 0.001009 | 0.52 | 0.28 |
| cumprod | 1000 | 0.004405 | 0.002465 | 0.001746 | 0.71 | 0.40 |
| sort | 1000 | 0.002273 | 0.0156 | 0.04214 | 2.70 | 18.54 |
| argsort | 1000 | 0.009153 | 0.01441 | 0.02571 | 1.78 | 2.81 |
| add | 100000 | 0.01411 | 0.08201 | 0.01154 | 0.14 | 0.82 |
| mul | 100000 | 0.01207 | 0.08278 | 0.01153 | 0.14 | 0.96 |
| exp | 100000 | 0.04236 | 0.0883 | 0.1071 | 1.21 | 2.53 |
| sin | 100000 | 0.05415 | 0.08878 | 0.1758 | 1.98 | 3.25 |
| relu | 100000 | 0.02333 | 0.08202 | 0.01264 | 0.15 | 0.54 |
| where | 100000 | 0.4244 | 0.3796 | 0.4041 | 1.06 | 0.95 |
| sum | 100000 | 0.01796 | 0.08033 | 0.02268 | 0.28 | 1.26 |
| mean | 100000 | 0.02053 | 0.08396 | 0.02269 | 0.27 | 1.11 |
| std | 100000 | 0.05995 | 0.1695 | 0.2733 | 1.61 | 4.56 |
| cumsum | 100000 | 0.2479 | 0.06222 | 0.05943 | 0.96 | 0.24 |
| cumprod | 100000 | 0.2432 | 0.1225 | 0.08935 | 0.73 | 0.37 |
| sort | 100000 | 0.2677 | 14.41 | 2.462 | 0.17 | 9.20 |
| argsort | 100000 | 1.248 | 7.504 | 2.443 | 0.33 | 1.96 |
| add | 10000000 | 6.575 | 1.116 | 0.3346 | 0.30 | 0.05 |
| mul | 10000000 | 6.595 | 1.075 | 0.2942 | 0.27 | 0.04 |
| exp | 10000000 | 7.641 | 1.063 | 1.085 | 1.02 | 0.14 |
| sin | 10000000 | 9.073 | 1.005 | 2.418 | 2.41 | 0.27 |
| relu | 10000000 | 5.135 | 0.9826 | 0.2685 | 0.27 | 0.05 |
| where | 10000000 | 46.86 | 1.249 | 1.37 | 1.10 | 0.03 |
| sum | 10000000 | 2.034 | 0.03688 | 0.1509 | 4.09 | 0.07 |
| mean | 10000000 | 2.032 | 0.03937 | 0.1496 | 3.80 | 0.07 |
| std | 10000000 | 10.24 | 0.2255 | 4.007 | 17.77 | 0.39 |
| cumsum | 10000000 | 27.07 | 9.128 | 6.152 | 0.67 | 0.23 |
| cumprod | 10000000 | 26.32 | 14.4 | 8.984 | 0.62 | 0.34 |
| sort | 10000000 | 43.61 | 960.7 | 315.7 | 0.33 | 7.24 |
| argsort | 10000000 | 326.8 | 962.1 | 266.4 | 0.28 | 0.82 |
| sum_dim1 | 1000000 | 0.2279 | 0.05722 | 0.08827 | 1.54 | 0.39 |
| softmax_dim1 | 1000000 | 1.979 | 0.03524 | 0.1842 | 5.23 | 0.09 |
| logsumexp_dim1 | 1000000 | 1.458 | 0.2182 | 0.1664 | 0.76 | 0.11 |
| matmul | 64 | 0.0186 | 0.01916 | 0.04389 | 2.29 | 2.36 |
| matmul | 256 | 0.03876 | 0.03881 | 0.7323 | 18.87 | 18.89 |
| matmul | 1024 | 0.274 | 0.2635 | 3.913 | 14.85 | 14.28 |
| fft | 1024 | 0.01497 | 0.02409 | 0.01453 | 0.60 | 0.97 |
| rfft | 1024 | 0.009729 | 0.01799 | 0.01153 | 0.64 | 1.19 |
| fft | 65536 | 0.9521 | 0.7516 | 0.9621 | 1.28 | 1.01 |
| rfft | 65536 | 0.4171 | 0.5392 | 0.76 | 1.41 | 1.82 |
| fft | 1048576 | 34.09 | 1.016 | 17.53 | 17.25 | 0.51 |
| rfft | 1048576 | 15.12 | 0.7052 | 14.21 | 20.15 | 0.94 |

Run-to-run variation: for 15 of 51 rows the slowest and fastest of the three runs differ by more than 1.5 times in at least one library: `add` at 100 000, `argsort` at 100 000, `exp` at 1 000, `exp` at 100 000, `fft` at 1 048 576, `matmul` at 64, `matmul` at 256, `matmul` at 1 024, `mul` at 100 000, `relu` at 100 000, `sin` at 100 000, `sin` at 10 000 000, `softmax_dim1` at 1 000 000, `std` at 10 000 000, `where` at 100 000. Ratios on those rows are indications, not measurements; torch (128 threads) varies most at 100 000 elements and on the 1 048 576-sample transforms.

## Reading the table

Against torch (thresholds: below 0.87 is faster, above 1.15 is slower):

Series is faster than torch (ratio below 0.87):
- `add` at 1 000, 100 000, 10 000 000 (0.14 to 0.67)
- `mul` at 1 000, 100 000, 10 000 000 (0.14 to 0.68)
- `relu` at 1 000, 100 000, 10 000 000 (0.15 to 0.43)
- `sum` at 1 000, 100 000 (0.28 to 0.45)
- `mean` at 1 000, 100 000 (0.19 to 0.27)
- `cumsum` at 1 000, 10 000 000 (0.52 to 0.67)
- `cumprod` at 1 000, 100 000, 10 000 000 (0.62 to 0.73)
- `sort` at 100 000, 10 000 000 (0.17 to 0.33)
- `argsort` at 100 000, 10 000 000 (0.28 to 0.33)
- `logsumexp_dim1` at 1 000 000 (0.76)
- `fft` at 1 024 (0.60)
- `rfft` at 1 024 (0.64)

Within about 15 percent, read as ties (0.87 to 1.15):
- `where` at 1 000, 100 000, 10 000 000 (0.98 to 1.10)
- `std` at 1 000 (0.99)
- `cumsum` at 100 000 (0.96)
- `exp` at 10 000 000 (1.02)

Series is slower than torch (ratio above 1.15):
- `exp` at 1 000, 100 000 (1.21 to 2.55)
- `sin` at 1 000, 100 000, 10 000 000 (1.98 to 2.48)
- `sort` at 1 000 (2.70)
- `argsort` at 1 000 (1.78)
- `std` at 100 000, 10 000 000 (1.61 to 17.77)
- `sum` at 10 000 000 (4.09)
- `mean` at 10 000 000 (3.80)
- `sum_dim1` at 1 000 000 (1.54)
- `softmax_dim1` at 1 000 000 (5.23)
- `matmul` at 64, 256, 1 024 (2.29 to 18.87)
- `fft` at 65 536, 1 048 576 (1.28 to 17.25)
- `rfft` at 65 536, 1 048 576 (1.41 to 20.15)

Against numpy:

Series is faster than numpy (ratio below 0.87):
- `relu` at 1 000, 100 000, 10 000 000 (0.05 to 0.54)
- `sum` at 1 000, 10 000 000 (0.07 to 0.61)
- `mean` at 1 000, 10 000 000 (0.07 to 0.18)
- `std` at 1 000, 10 000 000 (0.39 to 0.55)
- `cumsum` at 1 000, 100 000, 10 000 000 (0.23 to 0.28)
- `cumprod` at 1 000, 100 000, 10 000 000 (0.34 to 0.40)
- `add` at 100 000, 10 000 000 (0.05 to 0.82)
- `mul` at 10 000 000 (0.04)
- `exp` at 10 000 000 (0.14)
- `sin` at 10 000 000 (0.27)
- `where` at 10 000 000 (0.03)
- `argsort` at 10 000 000 (0.82)
- `sum_dim1` at 1 000 000 (0.39)
- `softmax_dim1` at 1 000 000 (0.09)
- `logsumexp_dim1` at 1 000 000 (0.11)
- `fft` at 1 048 576 (0.51)

Within about 15 percent, read as ties (0.87 to 1.15):
- `mul` at 100 000 (0.96)
- `where` at 100 000 (0.95)
- `mean` at 100 000 (1.11)
- `fft` at 1 024, 65 536 (0.97 to 1.01)
- `rfft` at 1 048 576 (0.94)

Series is slower than numpy (ratio above 1.15):
- `add` at 1 000 (1.59)
- `mul` at 1 000 (1.55)
- `exp` at 1 000, 100 000 (2.53 to 3.97)
- `sin` at 1 000, 100 000 (3.25 to 4.19)
- `where` at 1 000 (1.44)
- `sort` at 1 000, 100 000, 10 000 000 (7.24 to 18.54)
- `argsort` at 1 000, 100 000 (1.96 to 2.81)
- `sum` at 100 000 (1.26)
- `std` at 100 000 (4.56)
- `matmul` at 64, 256, 1 024 (2.36 to 18.89)
- `rfft` at 1 024, 65 536 (1.19 to 1.82)

## Effect of the instruction set

The default build above uses the x86-64 baseline instruction set. The same library built once more with `-march=native` (Intel Xeon 6760P: AVX2, AVX-512, FMA), one run, gives these differences; rows where the two builds differ by less than 1.3 times are left out.

**Performance: Series built with the default flags and with `-march=native` (float32, one run each)**

| op | n | Series ms (default build) | Series ms (`-march=native`) | torch ms | Series / torch (default) | Series / torch (native) |
|---|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.000766 | 0.000589 | 0.001143 | 0.67 | 0.52 |
| relu | 1000 | 0.000417 | 0.000313 | 0.000968 | 0.43 | 0.32 |
| where | 1000 | 0.002156 | 0.001383 | 0.002203 | 0.98 | 0.63 |
| std | 1000 | 0.005047 | 0.003874 | 0.005104 | 0.99 | 0.76 |
| sort | 1000 | 0.04214 | 0.02323 | 0.0156 | 2.70 | 1.49 |
| exp | 100000 | 0.1071 | 0.04518 | 0.0883 | 1.21 | 0.51 |
| sin | 100000 | 0.1758 | 0.07779 | 0.08878 | 1.98 | 0.88 |
| relu | 100000 | 0.01264 | 0.00914 | 0.08202 | 0.15 | 0.11 |
| where | 100000 | 0.4041 | 0.01404 | 0.3796 | 1.06 | 0.04 |
| std | 100000 | 0.2733 | 0.1565 | 0.1695 | 1.61 | 0.92 |
| relu | 10000000 | 0.2685 | 0.169 | 0.9826 | 0.27 | 0.17 |
| where | 10000000 | 1.37 | 0.2792 | 1.249 | 1.10 | 0.22 |
| sum_dim1 | 1000000 | 0.08827 | 0.05475 | 0.05722 | 1.54 | 0.96 |
| matmul | 64 | 0.04389 | 0.02511 | 0.01916 | 2.29 | 1.31 |
| matmul | 256 | 0.7323 | 0.4041 | 0.03881 | 18.87 | 10.41 |

## Remaining gaps

`matmul` is the largest: the tables above were measured before OpenBLAS was linked into the Linux build, when the product ran on a threaded loop of our own (14.9 times torch at side 1 024, 3.9 ms against 0.26 ms). With OpenBLAS linked, three further runs of the same program gave 3.1 ms at the median (about 12 times torch); a raw `sgemm` of the same size in the same process takes within a few per cent of the Series call, so the gap lies in the BLAS kernels and not in the wrapper; [the linear algebra report](SERIES_LINALG_BENCHMARKING.md) has the float64 products and the factorisations on that build. `exp` and `sin` at small sizes run through the C library one element at a time; `sum` and `mean` at 10 million elements, `std` at large sizes, `softmax` over the last dimension, the sort of 1 000 elements and `rfft` at 65 536 and 1 048 576 samples are also slower than torch. Each number is the median of three runs; ratios within about 15 percent of 1 should be read as ties.

## Not measured

Float64 and integer dtypes, non-contiguous inputs, autograd, MPS and CUDA, thread-count sweeps for any library, the complex fft path, and macOS. The `Series / torch` ratios compare a Series built on its own kernels with the libtorch build in the conda env; torch used 128 intra-op threads here.

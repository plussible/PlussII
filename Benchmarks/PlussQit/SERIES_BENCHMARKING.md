# Series against torch and numpy

Elementwise, reduction, cumulative, sort, matrix product and Fourier-transform workloads on `pluss::Series`, `torch::Tensor`
(python torch) and numpy, with the same operation, dtype (float32) and shape in each library. Every number is a median of
repeated calls after two warm-up calls, and all three libraries ran in one job on one node of the cluster, so every ratio
divides two times from the same machine. Speed parity is not claimed: the tables show both wins and losses.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-28 |
| Source revision | `598e2363f` |
| Machine | Node `cn3` of the cluster: 2 x Intel Xeon 6760P (64 cores each, 128 cores, 256 hardware threads), Linux 4.18; the whole node was reserved for the job (`--exclusive`) |
| Build | `pluss` release build, GCC 13.2.0, x86-64; CPU only; no vendor BLAS library is linked into this build |
| Python side | python 3.12 (conda env): numpy 2.2.2, torch 2.5.1 (128 intra-op threads, its default); Series threads: the library default, not changed |
| Load | Nothing else ran on the node: the load average was 0.4 before the job started and 1.8 after it ended. |

## Reproduce

Build `series_bench.cpp` as a program with `pluss` (a `[target.series_bench]` entry in `plussmap.toml` with `sources = ["PlussQit/benchmarks/series_bench.cpp"]`, then `tool/pluss build --release --target series_bench`), and run the comparison with the conda env first on `PATH`:

```bash
python3 PlussQit/benchmarks/series_bench.py <path to series_bench> --json series.json
```

`series_bench.cpp` times Series; `series_bench.py` times numpy and torch on the same workloads, runs the executable and prints
the table below (`--quick` runs two sizes with fewer repeats). The program checks `matmul` and `sort` on small inputs before
timing. Inputs are random normal float32 with a fixed seed per library; the generators differ, so values differ and only
shapes and dtypes match. Each call's result is read (first byte) so deferred work cannot be skipped. Sizes: 1 000, 100 000 and
10 000 000 elements for the 1-D operations; a 1000 x 1000 matrix for the row reductions (`n` shows 1 000 000 elements); square
matrices of side 64, 256 and 1024 for `matmul`; signals of 1 024, 65 536 and 1 048 576 samples for `fft`/`rfft` (the transform
is followed by `abs`). Repeats: 200 (n up to 100 000) or 20 for elementwise and reductions, 5 to 50 for sort, 10 to 100 for
matmul and fft.

Raw output: [`series_bench_linux_x86_64_2026-12-28.txt`](../../PlussQit/benchmarks/series_bench_linux_x86_64_2026-12-28.txt).

## Results (milliseconds; ratio below 1 means Series is faster)

**Performance: Series, torch and numpy on one node (float32, medians)**

| op | n | numpy ms | torch ms | Series ms | Series / torch | Series / numpy |
|---|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.000481 | 0.001138 | 0.000857 | 0.75 | 1.78 |
| mul | 1000 | 0.000481 | 0.001056 | 0.000867 | 0.82 | 1.80 |
| exp | 1000 | 0.000858 | 0.001299 | 0.004867 | 3.75 | 5.67 |
| sin | 1000 | 0.000969 | 0.001627 | 0.003478 | 2.14 | 3.59 |
| relu | 1000 | 0.00098 | 0.0009519 | 0.000444 | 0.47 | 0.45 |
| where | 1000 | 0.001471 | 0.002215 | 0.002461 | 1.11 | 1.67 |
| sum | 1000 | 0.001046 | 0.001243 | 0.000761 | 0.61 | 0.73 |
| mean | 1000 | 0.003548 | 0.003155 | 0.000631 | 0.20 | 0.18 |
| std | 1000 | 0.009439 | 0.004998 | 0.005531 | 1.11 | 0.59 |
| cumsum | 1000 | 0.003601 | 0.001899 | 0.001037 | 0.55 | 0.29 |
| cumprod | 1000 | 0.004395 | 0.002438 | 0.001773 | 0.73 | 0.40 |
| sort | 1000 | 0.002253 | 0.01528 | 0.03595 | 2.35 | 15.96 |
| argsort | 1000 | 0.009161 | 0.01427 | 0.02768 | 1.94 | 3.02 |
| add | 100000 | 0.02256 | 0.05868 | 0.01182 | 0.20 | 0.52 |
| mul | 100000 | 0.01429 | 0.05793 | 0.01175 | 0.20 | 0.82 |
| exp | 100000 | 0.04126 | 0.06256 | 0.4426 | 7.08 | 10.73 |
| sin | 100000 | 0.05509 | 0.06486 | 0.7252 | 11.18 | 13.16 |
| relu | 100000 | 0.02479 | 0.06161 | 0.01267 | 0.21 | 0.51 |
| where | 100000 | 0.4231 | 0.1695 | 0.4068 | 2.40 | 0.96 |
| sum | 100000 | 0.018 | 0.06494 | 0.02282 | 0.35 | 1.27 |
| mean | 100000 | 0.02055 | 0.06699 | 0.02271 | 0.34 | 1.11 |
| std | 100000 | 0.0602 | 0.1301 | 0.8444 | 6.49 | 14.03 |
| cumsum | 100000 | 0.2478 | 0.06219 | 0.05949 | 0.96 | 0.24 |
| cumprod | 100000 | 0.2432 | 0.1225 | 0.08942 | 0.73 | 0.37 |
| sort | 100000 | 0.2686 | 7.361 | 3.339 | 0.45 | 12.43 |
| argsort | 100000 | 1.249 | 7.533 | 3.112 | 0.41 | 2.49 |
| add | 10000000 | 6.576 | 1.345 | 0.5702 | 0.42 | 0.09 |
| mul | 10000000 | 6.623 | 1.206 | 0.5763 | 0.48 | 0.09 |
| exp | 10000000 | 7.597 | 1.258 | 1.57 | 1.25 | 0.21 |
| sin | 10000000 | 8.868 | 1.514 | 2.464 | 1.63 | 0.28 |
| relu | 10000000 | 5.125 | 1.057 | 0.585 | 0.55 | 0.11 |
| where | 10000000 | 47.01 | 1.273 | 1.466 | 1.15 | 0.03 |
| sum | 10000000 | 1.99 | 0.03631 | 0.5807 | 15.99 | 0.29 |
| mean | 10000000 | 1.991 | 0.03734 | 0.5769 | 15.45 | 0.29 |
| std | 10000000 | 10.14 | 0.154 | 4.867 | 31.61 | 0.48 |
| cumsum | 10000000 | 27.17 | 9.129 | 6.122 | 0.67 | 0.23 |
| cumprod | 10000000 | 26.44 | 14.44 | 8.971 | 0.62 | 0.34 |
| sort | 10000000 | 43.54 | 964.9 | 364.3 | 0.38 | 8.37 |
| argsort | 10000000 | 325.9 | 964.9 | 353 | 0.37 | 1.08 |
| sum_dim1 | 1000000 | 0.2216 | 0.05639 | 0.5284 | 9.37 | 2.38 |
| softmax_dim1 | 1000000 | 1.987 | 0.017 | 10.79 | 635.07 | 5.43 |
| logsumexp_dim1 | 1000000 | 1.475 | 0.1877 | 8.955 | 47.72 | 6.07 |
| matmul | 64 | 0.01179 | 0.01189 | 0.1148 | 9.66 | 9.74 |
| matmul | 256 | 0.02004 | 0.01831 | 17.07 | 932.52 | 851.83 |
| matmul | 1024 | 0.2471 | 0.2394 | 8250 | 34462.97 | 33382.57 |
| fft | 1024 | 0.01492 | 0.02352 | 0.01492 | 0.63 | 1.00 |
| rfft | 1024 | 0.009654 | 0.01798 | 0.01141 | 0.63 | 1.18 |
| fft | 65536 | 0.9687 | 0.8681 | 0.9791 | 1.13 | 1.01 |
| rfft | 65536 | 0.4201 | 0.5402 | 0.7392 | 1.37 | 1.76 |
| fft | 1048576 | 33.52 | 1.041 | 18.16 | 17.46 | 0.54 |
| rfft | 1048576 | 13.87 | 0.7143 | 14.32 | 20.05 | 1.03 |

## Reading the table

Series is faster than torch on:
- `add` and `mul` at 100 000 and 10 million elements (0.20 and 0.42 to 0.48) and at 1 000 elements (0.75 to 0.82); `relu` at every size (0.21 to 0.55);
- `sum` and `mean` at 1 000 and 100 000 elements (0.20 to 0.61), `cumsum` and `cumprod` at every size (0.55 to 0.96);
- `sort` and `argsort` at 100 000 and 10 million elements (0.37 to 0.45);
- `fft` and `rfft` at 1 024 samples (0.63).

Series is slower than torch on:
- `exp` and `sin` at every size (1.25 to 11.18; the largest gaps are at 100 000 elements, 7.08 and 11.18);
- `where` at every size (1.11 to 2.40), `std` at every size (1.11 to 31.61, 6.49 at 100 000 and 31.61 at 10 million elements);
- `sum` and `mean` at 10 million elements (16 and 15 times), `sum(dim)` over a 1000 x 1000 matrix (9.4), `softmax` (635) and `logsumexp` (48) over the last dimension of that matrix;
- `matmul` (9.7 at side 64, 933 at 256, 34 463 at 1 024: 8 250 ms against 0.24 ms for the 1 024 x 1 024 product);
- `sort` and `argsort` at 1 000 elements (1.9 to 2.4), and `fft` and `rfft` at 65 536 samples (1.13 to 1.37) and 1 048 576 samples (17 to 20).

Against numpy, Series is faster on large elementwise work (`add`, `mul`, `exp`, `sin`, `relu`, `where` at 10 million elements: 0.03 to 0.28), on `cumsum` and `cumprod` at every size (0.23 to 0.40) and on `mean` at 1 000 elements (0.18); it is slower on `exp` and `sin` at 1 000 and 100 000 elements and `std` at 100 000 (3.6 to 14), on `sort` (8 to 16 times at 1 000, 100 000 and 10 million elements), on `matmul` (9.7 to 33 000) and on the row reductions and `softmax`/`logsumexp` (2.4 to 6.1).

The large `matmul`, `softmax`, `logsumexp`, `sum(dim)` and small-input transcendental gaps are properties of this Linux build, not noise: no vendor BLAS library is linked into it, and the vector-maths paths that the macOS build uses are not present on Linux. Each number is the median of one run, so ratios within about 15 percent of 1 (`where` at 1 000 and 10 million elements, `fft` at 65 536 samples) should be read as ties.

## Not measured

Float64 and integer dtypes, non-contiguous inputs, autograd, MPS and CUDA, thread-count sweeps for any library, the complex fft path, and macOS. The `Series / torch` ratios compare a Series built on its own kernels with the libtorch build in the conda env; torch used 128 intra-op threads here.

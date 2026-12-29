# Series against MATLAB

The operations of [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md) (float32) timed in MATLAB, shown beside numpy, torch and
Series from the same run. All of it ran in one job on one node of the cluster, so every ratio divides two times from the same
machine. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| Source revision | `39cae3f58` |
| Machine | Node `cn3` of the cluster: 2 x Intel Xeon 6760P (128 cores, 256 hardware threads), Linux 4.18; the whole node was reserved (`--exclusive`) |
| Pluss build | `pluss` release build with the flags `pluss` sets itself (the conda compiler flags were cleared), GCC 13.2.0, x86-64 baseline instruction set, CPU only, no vendor BLAS library linked; the pluss, numpy and torch figures are the medians of three runs from [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md), run on the same node just before MATLAB |
| MATLAB | R2023a Update 8 (9.14.0.2891782), run headless with `matlab -batch`; no toolbox needed; `maxNumCompThreads` 128, no parallel pool |
| Load | Nothing else ran on the node (reserved with `--exclusive`); the load average was 4.2 when MATLAB started. |

## Reproduce

```bash
python3 PlussQit/benchmarks/series_bench.py <path to series_bench> --json series.json   # as in SERIES_BENCHMARKING.md
python3 PlussQit/benchmarks/series_vs_matlab.py series.json --matlab <path to matlab>
```

`series_vs_matlab.m` runs the same operations on `single` arrays of the same sizes (`randn`, seed 1) and times each with
`timeit`. `where` is `r = b; r(c) = a(c)`; `softmax` and `logsumexp` are written out with `max`, `exp` and `sum`; MATLAB has no `rfft`,
so only `fft` is compared. `timeit` warns that calls under a microsecond are measured inaccurately; those 1 000-element rows
are dominated by call overhead in every library and should be read as ties in kind, not as precise ratios. MATLAB uses its own
multithreaded kernels at their default setting.

Raw output: [`series_vs_matlab_linux_x86_64_2026-12-29.txt`](../../PlussQit/benchmarks/series_vs_matlab_linux_x86_64_2026-12-29.txt). `n/a` means MATLAB's `timeit` returned 0 ms for that row (`add`, `mul` and `sum` at 1 000 elements) or has no equivalent (`rfft`).

## Results (milliseconds; ratio below 1 means Series is faster)

**Performance: Series, MATLAB, numpy and torch on one node (float32)**

| op | n | numpy ms | torch ms | MATLAB ms | Series ms | Series / MATLAB | Series / torch |
|---|---:|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.000481 | 0.001143 | n/a | 0.000766 | n/a | 0.67 |
| mul | 1000 | 0.000485 | 0.001113 | n/a | 0.000754 | n/a | 0.68 |
| exp | 1000 | 0.0008519 | 0.001326 | 0.01766 | 0.003382 | 0.19 | 2.55 |
| sin | 1000 | 0.000965 | 0.00163 | 0.03225 | 0.004042 | 0.13 | 2.48 |
| relu | 1000 | 0.000975 | 0.000968 | 0.001076 | 0.000417 | 0.39 | 0.43 |
| where | 1000 | 0.001501 | 0.002203 | 0.003107 | 0.002156 | 0.69 | 0.98 |
| sum | 1000 | 0.000994 | 0.001333 | n/a | 0.000605 | n/a | 0.45 |
| mean | 1000 | 0.003414 | 0.003168 | 0.000655 | 0.000602 | 0.92 | 0.19 |
| std | 1000 | 0.009204 | 0.005104 | 0.001155 | 0.005047 | 4.37 | 0.99 |
| cumsum | 1000 | 0.003622 | 0.001935 | 0.000471 | 0.001009 | 2.14 | 0.52 |
| cumprod | 1000 | 0.004405 | 0.002465 | 0.002042 | 0.001746 | 0.86 | 0.71 |
| sort | 1000 | 0.002273 | 0.0156 | 0.008008 | 0.04214 | 5.26 | 2.70 |
| argsort | 1000 | 0.009153 | 0.01441 | 0.01169 | 0.02571 | 2.20 | 1.78 |
| add | 100000 | 0.01411 | 0.08201 | 0.02468 | 0.01154 | 0.47 | 0.14 |
| mul | 100000 | 0.01207 | 0.08278 | 0.04924 | 0.01153 | 0.23 | 0.14 |
| exp | 100000 | 0.04236 | 0.0883 | 0.05662 | 0.1071 | 1.89 | 1.21 |
| sin | 100000 | 0.05415 | 0.08878 | 0.08002 | 0.1758 | 2.20 | 1.98 |
| relu | 100000 | 0.02333 | 0.08202 | 0.04559 | 0.01264 | 0.28 | 0.15 |
| where | 100000 | 0.4244 | 0.3796 | 0.9646 | 0.4041 | 0.42 | 1.06 |
| sum | 100000 | 0.01796 | 0.08033 | 0.05049 | 0.02268 | 0.45 | 0.28 |
| mean | 100000 | 0.02053 | 0.08396 | 0.03666 | 0.02269 | 0.62 | 0.27 |
| std | 100000 | 0.05995 | 0.1695 | 0.1515 | 0.2733 | 1.80 | 1.61 |
| cumsum | 100000 | 0.2479 | 0.06222 | 0.05964 | 0.05943 | 1.00 | 0.96 |
| cumprod | 100000 | 0.2432 | 0.1225 | 0.09036 | 0.08935 | 0.99 | 0.73 |
| sort | 100000 | 0.2677 | 14.41 | 2.363 | 2.462 | 1.04 | 0.17 |
| argsort | 100000 | 1.248 | 7.504 | 3.029 | 2.443 | 0.81 | 0.33 |
| add | 10000000 | 6.575 | 1.116 | 0.9427 | 0.3346 | 0.36 | 0.30 |
| mul | 10000000 | 6.595 | 1.075 | 0.9752 | 0.2942 | 0.30 | 0.27 |
| exp | 10000000 | 7.641 | 1.063 | 1.198 | 1.085 | 0.91 | 1.02 |
| sin | 10000000 | 9.073 | 1.005 | 1.495 | 2.418 | 1.62 | 2.41 |
| relu | 10000000 | 5.135 | 0.9826 | 0.8572 | 0.2685 | 0.31 | 0.27 |
| where | 10000000 | 46.86 | 1.249 | 110.1 | 1.37 | 0.01 | 1.10 |
| sum | 10000000 | 2.034 | 0.03688 | 0.0777 | 0.1509 | 1.94 | 4.09 |
| mean | 10000000 | 2.032 | 0.03937 | 0.0777 | 0.1496 | 1.92 | 3.80 |
| std | 10000000 | 10.24 | 0.2255 | 1.213 | 4.007 | 3.30 | 17.77 |
| cumsum | 10000000 | 27.07 | 9.128 | 8.274 | 6.152 | 0.74 | 0.67 |
| cumprod | 10000000 | 26.32 | 14.4 | 10.86 | 8.984 | 0.83 | 0.62 |
| sort | 10000000 | 43.61 | 960.7 | 173.5 | 315.7 | 1.82 | 0.33 |
| argsort | 10000000 | 326.8 | 962.1 | 215.3 | 266.4 | 1.24 | 0.28 |
| sum_dim1 | 1000000 | 0.2279 | 0.05722 | 0.1187 | 0.08827 | 0.74 | 1.54 |
| softmax_dim1 | 1000000 | 1.979 | 0.03524 | 0.6236 | 0.1842 | 0.30 | 5.23 |
| logsumexp_dim1 | 1000000 | 1.458 | 0.2182 | 0.5492 | 0.1664 | 0.30 | 0.76 |
| matmul | 64 | 0.0186 | 0.01916 | 1.598 | 0.04389 | 0.03 | 2.29 |
| matmul | 256 | 0.03876 | 0.03881 | 1.042 | 0.7323 | 0.70 | 18.87 |
| matmul | 1024 | 0.274 | 0.2635 | 1.866 | 3.913 | 2.10 | 14.85 |
| fft | 1024 | 0.01497 | 0.02409 | 0.01565 | 0.01453 | 0.93 | 0.60 |
| rfft | 1024 | 0.009729 | 0.01799 | n/a | 0.01153 | n/a | 0.64 |
| fft | 65536 | 0.9521 | 0.7516 | 1.251 | 0.9621 | 0.77 | 1.28 |
| rfft | 65536 | 0.4171 | 0.5392 | n/a | 0.76 | n/a | 1.41 |
| fft | 1048576 | 34.09 | 1.016 | 2.672 | 17.53 | 6.56 | 17.25 |
| rfft | 1048576 | 15.12 | 0.7052 | n/a | 14.21 | n/a | 20.15 |

## Reading the table

Against MATLAB (thresholds: below 0.87 is faster, above 1.15 is slower; `n/a` rows have no usable MATLAB time):

Series is faster than MATLAB:
- `exp` at 1 000 (0.19)
- `sin` at 1 000 (0.13)
- `relu` at 1 000, 100 000, 10 000 000 (0.28 to 0.39)
- `where` at 1 000, 100 000, 10 000 000 (0.01 to 0.69)
- `cumprod` at 1 000, 10 000 000 (0.83 to 0.86)
- `add` at 100 000, 10 000 000 (0.36 to 0.47)
- `mul` at 100 000, 10 000 000 (0.23 to 0.30)
- `sum` at 100 000 (0.45)
- `mean` at 100 000 (0.62)
- `argsort` at 100 000 (0.81)
- `cumsum` at 10 000 000 (0.74)
- `sum_dim1` at 1 000 000 (0.74)
- `softmax_dim1` at 1 000 000 (0.30)
- `logsumexp_dim1` at 1 000 000 (0.30)
- `matmul` at 64, 256 (0.03 to 0.70)
- `fft` at 65 536 (0.77)

Within about 15 percent, read as ties:
- `mean` at 1 000 (0.92)
- `cumsum` at 100 000 (1.00)
- `cumprod` at 100 000 (0.99)
- `sort` at 100 000 (1.04)
- `exp` at 10 000 000 (0.91)
- `fft` at 1 024 (0.93)

Series is slower than MATLAB:
- `std` at 1 000, 100 000, 10 000 000 (1.80 to 4.37)
- `cumsum` at 1 000 (2.14)
- `sort` at 1 000, 10 000 000 (1.82 to 5.26)
- `argsort` at 1 000, 10 000 000 (1.24 to 2.20)
- `exp` at 100 000 (1.89)
- `sin` at 100 000, 10 000 000 (1.62 to 2.20)
- `sum` at 10 000 000 (1.94)
- `mean` at 10 000 000 (1.92)
- `matmul` at 1 024 (2.10)
- `fft` at 1 048 576 (6.56)

The `matmul`, `std`, `sum`/`mean` at 10 million elements and `fft` at 1 048 576 samples gaps are described in [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md). MATLAB's `timeit` warns for calls under a microsecond; those 1 000-element rows are dominated by call overhead in every library and should be read as ties in kind, not as precise ratios.

No accuracy comparison is needed for these operations beyond the result checks inside `series_bench.cpp`; the values were not compared element by element across libraries because each draws its own random inputs.

## Not measured

Float64 and integer types, non-contiguous inputs, `rfft` (no MATLAB equivalent), MATLAB with GPU arrays, thread-count sweeps, and macOS.

# Series against MATLAB

The operations of [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md) (float32) timed in MATLAB, shown beside numpy, torch and
Series from the same run. All of it ran in one job on one node of the cluster, so every ratio divides two times from the same
machine. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-28 |
| Source revision | `598e2363f` |
| Machine | Node `cn3` of the cluster: 2 x Intel Xeon 6760P (128 cores, 256 hardware threads), Linux 4.18; the whole node was reserved (`--exclusive`) |
| Pluss build | `pluss` release build, GCC 13.2.0, x86-64, CPU only, no vendor BLAS library linked; the pluss, numpy and torch figures are those of [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md), run on the same node just before MATLAB |
| MATLAB | R2023a Update 8 (9.14.0.2891782), run headless with `matlab -batch`; no toolbox needed; `maxNumCompThreads` 128, no parallel pool |
| Load | Nothing else ran on the node: the load average was 1.1 before MATLAB started and 8.6 while it ran. |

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

Raw output: [`series_vs_matlab_linux_x86_64_2026-12-28.txt`](../../PlussQit/benchmarks/series_vs_matlab_linux_x86_64_2026-12-28.txt). `n/a` means MATLAB's `timeit` returned 0 ms for that row (`add`, `mul` and `sum` at 1 000 elements) or has no equivalent (`rfft`).

## Results (milliseconds; Series / MATLAB below 1 means Series is faster)

**Performance: Series, MATLAB, torch and numpy on one node (float32, medians)**

| op | n | numpy ms | torch ms | MATLAB ms | Series ms | Series / MATLAB | Series / torch |
|---|---:|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.000481 | 0.001138 | n/a | 0.000857 | n/a | 0.75 |
| mul | 1000 | 0.000481 | 0.001056 | n/a | 0.000867 | n/a | 0.82 |
| exp | 1000 | 0.000858 | 0.001299 | 0.02942 | 0.004867 | 0.17 | 3.75 |
| sin | 1000 | 0.000969 | 0.001627 | 0.03118 | 0.003478 | 0.11 | 2.14 |
| relu | 1000 | 0.00098 | 0.0009519 | 0.001057 | 0.000444 | 0.42 | 0.47 |
| where | 1000 | 0.001471 | 0.002215 | 0.00298 | 0.002461 | 0.83 | 1.11 |
| sum | 1000 | 0.001046 | 0.001243 | n/a | 0.000761 | n/a | 0.61 |
| mean | 1000 | 0.003548 | 0.003155 | 0.00016 | 0.000631 | 3.94 | 0.20 |
| std | 1000 | 0.009439 | 0.004998 | 0.00116 | 0.005531 | 4.77 | 1.11 |
| cumsum | 1000 | 0.003601 | 0.001899 | 0.00046 | 0.001037 | 2.25 | 0.55 |
| cumprod | 1000 | 0.004395 | 0.002438 | 0.00202 | 0.001773 | 0.88 | 0.73 |
| sort | 1000 | 0.002253 | 0.01528 | 0.008052 | 0.03595 | 4.47 | 2.35 |
| argsort | 1000 | 0.009161 | 0.01427 | 0.01152 | 0.02768 | 2.40 | 1.94 |
| add | 100000 | 0.02256 | 0.05868 | 0.0476 | 0.01182 | 0.25 | 0.20 |
| mul | 100000 | 0.01429 | 0.05793 | 0.04949 | 0.01175 | 0.24 | 0.20 |
| exp | 100000 | 0.04126 | 0.06256 | 0.06661 | 0.4426 | 6.65 | 7.08 |
| sin | 100000 | 0.05509 | 0.06486 | 0.06003 | 0.7252 | 12.08 | 11.18 |
| relu | 100000 | 0.02479 | 0.06161 | 0.04335 | 0.01267 | 0.29 | 0.21 |
| where | 100000 | 0.4231 | 0.1695 | 0.9876 | 0.4068 | 0.41 | 2.40 |
| sum | 100000 | 0.018 | 0.06494 | 0.04737 | 0.02282 | 0.48 | 0.35 |
| mean | 100000 | 0.02055 | 0.06699 | 0.03812 | 0.02271 | 0.60 | 0.34 |
| std | 100000 | 0.0602 | 0.1301 | 0.1343 | 0.8444 | 6.29 | 6.49 |
| cumsum | 100000 | 0.2478 | 0.06219 | 0.05929 | 0.05949 | 1.00 | 0.96 |
| cumprod | 100000 | 0.2432 | 0.1225 | 0.08986 | 0.08942 | 1.00 | 0.73 |
| sort | 100000 | 0.2686 | 7.361 | 2.557 | 3.339 | 1.31 | 0.45 |
| argsort | 100000 | 1.249 | 7.533 | 2.91 | 3.112 | 1.07 | 0.41 |
| add | 10000000 | 6.576 | 1.345 | 0.9497 | 0.5702 | 0.60 | 0.42 |
| mul | 10000000 | 6.623 | 1.206 | 0.7837 | 0.5763 | 0.74 | 0.48 |
| exp | 10000000 | 7.597 | 1.258 | 1.178 | 1.57 | 1.33 | 1.25 |
| sin | 10000000 | 8.868 | 1.514 | 1.449 | 2.464 | 1.70 | 1.63 |
| relu | 10000000 | 5.125 | 1.057 | 0.8522 | 0.585 | 0.69 | 0.55 |
| where | 10000000 | 47.01 | 1.273 | 109.8 | 1.466 | 0.01 | 1.15 |
| sum | 10000000 | 1.99 | 0.03631 | 0.07677 | 0.5807 | 7.56 | 15.99 |
| mean | 10000000 | 1.991 | 0.03734 | 0.07808 | 0.5769 | 7.39 | 15.45 |
| std | 10000000 | 10.14 | 0.154 | 1.25 | 4.867 | 3.90 | 31.61 |
| cumsum | 10000000 | 27.17 | 9.129 | 8.486 | 6.122 | 0.72 | 0.67 |
| cumprod | 10000000 | 26.44 | 14.44 | 10.91 | 8.971 | 0.82 | 0.62 |
| sort | 10000000 | 43.54 | 964.9 | 172 | 364.3 | 2.12 | 0.38 |
| argsort | 10000000 | 325.9 | 964.9 | 214.5 | 353 | 1.65 | 0.37 |
| sum_dim1 | 1000000 | 0.2216 | 0.05639 | 0.1707 | 0.5284 | 3.10 | 9.37 |
| softmax_dim1 | 1000000 | 1.987 | 0.017 | 1.098 | 10.79 | 9.83 | 635.07 |
| logsumexp_dim1 | 1000000 | 1.475 | 0.1877 | 0.9066 | 8.955 | 9.88 | 47.72 |
| matmul | 64 | 0.01179 | 0.01189 | 1.097 | 0.1148 | 0.10 | 9.66 |
| matmul | 256 | 0.02004 | 0.01831 | 1.077 | 17.07 | 15.86 | 932.52 |
| matmul | 1024 | 0.2471 | 0.2394 | 2.166 | 8250 | 3809.33 | 34462.97 |
| fft | 1024 | 0.01492 | 0.02352 | 0.01916 | 0.01492 | 0.78 | 0.63 |
| rfft | 1024 | 0.009654 | 0.01798 | n/a | 0.01141 | n/a | 0.63 |
| fft | 65536 | 0.9687 | 0.8681 | 1.201 | 0.9791 | 0.82 | 1.13 |
| rfft | 65536 | 0.4201 | 0.5402 | n/a | 0.7392 | n/a | 1.37 |
| fft | 1048576 | 33.52 | 1.041 | 2.287 | 18.16 | 7.94 | 17.46 |
| rfft | 1048576 | 13.87 | 0.7143 | n/a | 14.32 | n/a | 20.05 |

## Reading the table

Series is faster than MATLAB on:
- `add`, `mul` and `relu` at 100 000 and 10 million elements (0.24 to 0.74), `where` at every size (0.01 to 0.83; MATLAB's `r(c) = a(c)` takes 110 ms at 10 million elements), and `sum`, `mean` at 100 000 elements (0.48 to 0.60);
- `cumsum` and `cumprod` at 10 million elements (0.72 and 0.82; level at 100 000) and `fft` at 1 024 and 65 536 samples (0.78 to 0.82);
- `exp` and `sin` at 1 000 elements (0.11 to 0.17), where MATLAB's call overhead dominates.

Series is slower than MATLAB on:
- `exp` and `sin` at 100 000 and 10 million elements (1.3 to 12), `std` at every size (3.9 to 6.3), and `sum`/`mean` at 10 million elements (7.4 to 7.6) and `mean` at 1 000 (3.9);
- `sort` and `argsort` at 1 000 (2.4 to 4.5) and at 10 million elements (1.7 to 2.1), level to 1.3 at 100 000;
- `sum(dim)` over a 1000 x 1000 matrix (3.1), `softmax` and `logsumexp` (9.8 to 9.9), `cumsum` at 1 000 elements (2.3), and `fft` at 1 048 576 samples (7.9);
- `matmul` at side 256 and 1 024 (16 and 3 809; MATLAB takes 2.2 ms for the 1 024 x 1 024 product, Series 8 250 ms), faster at side 64 (0.10).

Several of these gaps come from this Linux build having no vendor BLAS library and no vector-maths path, see [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md). MATLAB's `timeit` warns for calls under a microsecond; those 1 000-element rows are dominated by call overhead in every library and should be read as ties in kind, not as precise ratios.

No accuracy comparison is needed for these operations beyond the result checks inside `series_bench.cpp`; the values were not compared element by element across libraries because each draws its own random inputs.

## Not measured

Float64 and integer types, non-contiguous inputs, `rfft` (no MATLAB equivalent), MATLAB with GPU arrays, thread-count sweeps, and macOS.

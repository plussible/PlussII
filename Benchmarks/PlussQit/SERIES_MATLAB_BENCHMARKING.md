# Series against MATLAB

The operations of [SERIES_BENCHMARKING.md](SERIES_BENCHMARKING.md) (float32) timed in MATLAB, shown beside numpy, torch and
Series from that report's run. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1 |
| Pluss build | `build_cpp_env`, Release (`-O3`), Apple clang 21.0.0, CPU only; pluss and scikit-learn/scipy/torch figures are those of the earlier report run on the same data |
| MATLAB | R2025b Update 4 (25.2.0.3150157), run headless with `matlab -batch`; no toolbox needed for these operations; default thread count (10), no parallel pool |
| Load | Other sessions were using the machine; treat ratios near 1 as ties. MATLAB was run with nothing else of mine running. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussQit/benchmarks/series_bench.cpp build_cpp_env/series_bench
python3 PlussQit/benchmarks/series_bench.py build_cpp_env/series_bench --json /tmp/series.json
python3 PlussQit/benchmarks/series_vs_matlab.py /tmp/series.json
```

`series_vs_matlab.m` runs the same operations on `single` arrays of the same sizes (`randn`, seed 1) and times each with
`timeit`. `where` is `r = b; r(c) = a(c)`; `softmax` and `logsumexp` are written out with `max`, `exp` and `sum`; MATLAB has no `rfft`,
so only `fft` is compared. `timeit` warns that calls under a microsecond are measured inaccurately; those 1 000-element rows
are dominated by call overhead in every library and should be read as ties in kind, not as precise ratios. MATLAB uses its own
multithreaded kernels at their default setting.

Raw output: [`series_vs_matlab_darwin_arm64_2026-12-15.txt`](../../PlussQit/benchmarks/series_vs_matlab_darwin_arm64_2026-12-15.txt).

## Results (milliseconds; Series / MATLAB below 1 means Series is faster)

| op | n | numpy ms | torch ms | MATLAB ms | Series ms | Series / MATLAB | Series / torch |
|---|---:|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.0005 | 0.000875 | 0.008829 | 0.001542 | 0.17 | 1.76 |
| mul | 1000 | 0.0005 | 0.000875 | 0.0084 | 0.001459 | 0.17 | 1.67 |
| exp | 1000 | 0.002083 | 0.001708 | 0.01034 | 0.00125 | 0.12 | 0.73 |
| sin | 1000 | 0.002333 | 0.002167 | 0.01048 | 0.002958 | 0.28 | 1.37 |
| relu | 1000 | 0.001 | 0.001958 | 0.007513 | 0.003375 | 0.45 | 1.72 |
| where | 1000 | 0.001208 | 0.001584 | 0.02046 | 0.007541 | 0.37 | 4.76 |
| sum | 1000 | 0.000958 | 0.001208 | 0.006576 | 0.000292 | 0.04 | 0.24 |
| mean | 1000 | 0.003167 | 0.002542 | 0.1082 | 0.000459 | 0.00 | 0.18 |
| std | 1000 | 0.007792 | 0.005208 | 0.1536 | 0.006 | 0.04 | 1.15 |
| cumsum | 1000 | 0.0045 | 0.002 | 0.008962 | 0.001459 | 0.16 | 0.73 |
| cumprod | 1000 | 0.00475 | 0.002292 | 0.008315 | 0.001833 | 0.22 | 0.80 |
| sort | 1000 | 0.00975 | 0.01367 | 0.01354 | 0.01208 | 0.89 | 0.88 |
| argsort | 1000 | 0.01696 | 0.01379 | 0.02778 | 0.02183 | 0.79 | 1.58 |
| add | 100000 | 0.01054 | 0.02963 | 0.0746 | 0.006459 | 0.09 | 0.22 |
| mul | 100000 | 0.01092 | 0.04113 | 0.07354 | 0.005584 | 0.08 | 0.14 |
| exp | 100000 | 0.1681 | 0.07112 | 0.7584 | 0.04546 | 0.06 | 0.64 |
| sin | 100000 | 0.1935 | 0.0795 | 1.413 | 0.5442 | 0.39 | 6.85 |
| relu | 100000 | 0.03604 | 0.07812 | 0.1879 | 0.1605 | 0.85 | 2.05 |
| where | 100000 | 0.04333 | 0.05738 | 0.8942 | 0.5718 | 0.64 | 9.97 |
| sum | 100000 | 0.01821 | 0.04288 | 0.03745 | 0.005083 | 0.14 | 0.12 |
| mean | 100000 | 0.02017 | 0.04713 | 0.1248 | 0.005292 | 0.04 | 0.11 |
| std | 100000 | 0.05654 | 0.133 | 0.8924 | 0.07421 | 0.08 | 0.56 |
| cumsum | 100000 | 0.354 | 0.1016 | 0.1253 | 0.09358 | 0.75 | 0.92 |
| cumprod | 100000 | 0.3546 | 0.1311 | 0.1888 | 0.1283 | 0.68 | 0.98 |
| sort | 100000 | 1.581 | 6.837 | 4.052 | 7.583 | 1.87 | 1.11 |
| argsort | 100000 | 7.224 | 6.849 | 5.647 | 7.52 | 1.33 | 1.10 |
| add | 10000000 | 4.023 | 1.946 | 6.266 | 1.153 | 0.18 | 0.59 |
| mul | 10000000 | 4.172 | 1.968 | 4.16 | 1.162 | 0.28 | 0.59 |
| exp | 10000000 | 19.25 | 3.187 | 20.74 | 0.8284 | 0.04 | 0.26 |
| sin | 10000000 | 22.02 | 4.16 | 40.1 | 7.525 | 0.19 | 1.81 |
| relu | 10000000 | 6.381 | 3.024 | 5.735 | 5.237 | 0.91 | 1.73 |
| where | 10000000 | 7.274 | 2.323 | 85.14 | 13.89 | 0.16 | 5.98 |
| sum | 10000000 | 1.895 | 0.4573 | 1.672 | 0.3897 | 0.23 | 0.85 |
| mean | 10000000 | 1.91 | 0.4687 | 2.443 | 0.3826 | 0.16 | 0.82 |
| std | 10000000 | 8.958 | 2.72 | 7.194 | 2.203 | 0.31 | 0.81 |
| cumsum | 10000000 | 37.98 | 12.57 | 10.08 | 9.849 | 0.98 | 0.78 |
| cumprod | 10000000 | 38.13 | 15.59 | 15.87 | 12.88 | 0.81 | 0.83 |
| sort | 10000000 | 233.9 | 953.7 | 274.6 | 1187 | 4.32 | 1.24 |
| argsort | 10000000 | 1149 | 950.5 | 317.4 | 1140 | 3.59 | 1.20 |
| sum_dim1 | 1000000 | 0.1732 | 0.06642 | 0.474 | 0.8328 | 1.76 | 12.54 |
| softmax_dim1 | 1000000 | 3.094 | 0.7865 | 4.774 | 3.437 | 0.72 | 4.37 |
| logsumexp_dim1 | 1000000 | 2.68 | 0.8923 | 3.014 | 3.332 | 1.11 | 3.73 |
| matmul | 64 | 0.007083 | 0.001708 | 0.01162 | 0.001209 | 0.10 | 0.71 |
| matmul | 256 | 0.2252 | 0.02846 | 0.03046 | 0.028 | 0.92 | 0.98 |
| matmul | 1024 | 6.255 | 1.548 | 3.223 | 1.238 | 0.38 | 0.80 |
| fft | 1024 | 0.01154 | 0.01067 | 0.008449 | 0.007375 | 0.87 | 0.69 |
| rfft | 1024 | 0.008583 | 0.008417 | n/a | 0.005917 | n/a | 0.70 |
| fft | 65536 | 1.074 | 0.5964 | 4.04 | 0.4424 | 0.11 | 0.74 |
| rfft | 65536 | 0.4988 | 0.4965 | n/a | 0.3417 | n/a | 0.69 |
| fft | 1048576 | 22.79 | 8.065 | 11.95 | 7.534 | 0.63 | 0.93 |
| rfft | 1048576 | 11.08 | 8.509 | n/a | 6.019 | n/a | 0.71 |

## Reading the table

Series is faster than MATLAB on most of the workload: elementwise arithmetic and transcendental functions (0.04 to 0.3 at
large n, 3 to 20 times faster; `exp` at 10 million is 25 times faster), reductions (`sum`, `mean`, `std`: 0.04 to 0.31),
`where` (0.16 to 0.64), `matmul` (0.10 at 64, 0.92 at 256, 0.38 at 1024) and `fft` (0.11 to 0.87).

Series is slower than MATLAB on:
- `sort` and `argsort` at 100 000 and 10 million elements (1.3 to 4.3 times slower; level at 1 000);
- `sum` along an axis of a 1000 x 1000 matrix (1.8) and `logsumexp` (1.1);
- `cumsum`/`cumprod` at 10 million elements and `relu`, which are about level (0.8 to 0.98).

No accuracy comparison is needed for these operations beyond the result checks inside `series_bench.cpp`; the values were not compared element by element across libraries because each draws its own random inputs.

## Not measured

Float64 and integer types, non-contiguous inputs, `rfft` (no MATLAB equivalent), MATLAB with GPU arrays, and thread-count sweeps.

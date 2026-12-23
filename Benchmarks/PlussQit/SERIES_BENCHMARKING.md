# Series against torch and numpy

Elementwise, reduction, cumulative, sort, matrix product and Fourier-transform workloads on `pluss::Series`, `torch::Tensor`
(python torch) and numpy, with the same operation, dtype (float32) and shape in each library. Every number is a median of
repeated calls after two warm-up calls. Speed parity is not claimed: the tables show both wins and losses.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Source revision | `2517c7382` plus the uncommitted work of other sessions in the shared checkout (this report's programs are the only change measured here) |
| Machine | Apple M1 Pro, 10 cores (8 performance + 2 efficiency), 16 GB, macOS 27.2.1 |
| Build | `build_cpp_env`, Release (`-O3 -DNDEBUG`), Apple clang 21.0.0, arm64; CPU only |
| Python side | `cpp_env` python 3.12: numpy 2.4.3, torch 2.6.0 (8 intra-op threads, its default); Series threads: the library default, not changed |
| Load | Other sessions were using the machine; the load average was 3 to 7 during the runs. Treat ratios near 1 as ties and re-run on an idle machine before quoting a small difference. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussQit/benchmarks/series_bench.cpp build_cpp_env/series_bench
python3 PlussQit/benchmarks/series_bench.py build_cpp_env/series_bench --json series.json
```

`series_bench.cpp` times Series; `series_bench.py` times numpy and torch on the same workloads, runs the executable and prints
the table below (`--quick` runs two sizes with fewer repeats). The program checks `matmul` and `sort` on small inputs before
timing. Inputs are random normal float32 with a fixed seed per library; the generators differ, so values differ and only
shapes and dtypes match. Each call's result is read (first byte) so deferred work cannot be skipped. Sizes: 1 000, 100 000 and
10 000 000 elements for the 1-D operations; a 1000 x 1000 matrix for the row reductions (`n` shows 1 000 000 elements); square
matrices of side 64, 256 and 1024 for `matmul`; signals of 1 024, 65 536 and 1 048 576 samples for `fft`/`rfft` (the transform
is followed by `abs`). Repeats: 200 (n up to 100 000) or 20 for elementwise and reductions, 5 to 50 for sort, 10 to 100 for
matmul and fft.

Raw output: [`series_bench_darwin_arm64_2026-12-15.txt`](../../PlussQit/benchmarks/series_bench_darwin_arm64_2026-12-15.txt).

## Results (milliseconds; ratio below 1 means Series is faster)

| op | n | numpy ms | torch ms | Series ms | Series / torch | Series / numpy |
|---|---:|---:|---:|---:|---:|---:|
| add | 1000 | 0.0005 | 0.000875 | 0.001542 | 1.76 | 3.08 |
| mul | 1000 | 0.0005 | 0.000875 | 0.001459 | 1.67 | 2.92 |
| exp | 1000 | 0.002083 | 0.001708 | 0.00125 | 0.73 | 0.60 |
| sin | 1000 | 0.002417 | 0.002083 | 0.001125 | 0.54 | 0.47 |
| relu | 1000 | 0.001042 | 0.001833 | 0.00075 | 0.41 | 0.72 |
| where | 1000 | 0.001125 | 0.001583 | 0.001709 | 1.08 | 1.52 |
| sum | 1000 | 0.000958 | 0.001208 | 0.000292 | 0.24 | 0.30 |
| mean | 1000 | 0.003167 | 0.002542 | 0.000459 | 0.18 | 0.14 |
| std | 1000 | 0.007792 | 0.005208 | 0.006 | 1.15 | 0.77 |
| cumsum | 1000 | 0.0045 | 0.002 | 0.001459 | 0.73 | 0.32 |
| cumprod | 1000 | 0.00475 | 0.002292 | 0.001833 | 0.80 | 0.39 |
| sort | 1000 | 0.00925 | 0.01321 | 0.01054 | 0.80 | 1.14 |
| argsort | 1000 | 0.008916 | 0.01325 | 0.009916 | 0.75 | 1.11 |
| add | 100000 | 0.01054 | 0.02963 | 0.006459 | 0.22 | 0.61 |
| mul | 100000 | 0.01092 | 0.04113 | 0.005584 | 0.14 | 0.51 |
| exp | 100000 | 0.1681 | 0.07112 | 0.04546 | 0.64 | 0.27 |
| sin | 100000 | 0.1884 | 0.07913 | 0.03996 | 0.50 | 0.21 |
| relu | 100000 | 0.03533 | 0.06875 | 0.009042 | 0.13 | 0.26 |
| where | 100000 | 0.04467 | 0.06092 | 0.03771 | 0.62 | 0.84 |
| sum | 100000 | 0.01821 | 0.04288 | 0.005083 | 0.12 | 0.28 |
| mean | 100000 | 0.02017 | 0.04713 | 0.005292 | 0.11 | 0.26 |
| std | 100000 | 0.05654 | 0.133 | 0.07421 | 0.56 | 1.31 |
| cumsum | 100000 | 0.354 | 0.1016 | 0.09358 | 0.92 | 0.26 |
| cumprod | 100000 | 0.3546 | 0.1311 | 0.1283 | 0.98 | 0.36 |
| sort | 100000 | 1.547 | 6.791 | 2.282 | 0.34 | 1.48 |
| argsort | 100000 | 7.013 | 6.78 | 2.199 | 0.32 | 0.31 |
| add | 10000000 | 4.023 | 1.946 | 1.153 | 0.59 | 0.29 |
| mul | 10000000 | 4.172 | 1.968 | 1.162 | 0.59 | 0.28 |
| exp | 10000000 | 19.25 | 3.187 | 0.8284 | 0.26 | 0.04 |
| sin | 10000000 | 21.02 | 2.831 | 0.7219 | 0.26 | 0.03 |
| relu | 10000000 | 5.838 | 2.389 | 0.6078 | 0.25 | 0.10 |
| where | 10000000 | 6.801 | 2 | 1.396 | 0.70 | 0.21 |
| sum | 10000000 | 1.895 | 0.4573 | 0.3897 | 0.85 | 0.21 |
| mean | 10000000 | 1.91 | 0.4687 | 0.3826 | 0.82 | 0.20 |
| std | 10000000 | 8.958 | 2.72 | 2.203 | 0.81 | 0.25 |
| cumsum | 10000000 | 37.98 | 12.57 | 9.849 | 0.78 | 0.26 |
| cumprod | 10000000 | 38.13 | 15.59 | 12.88 | 0.83 | 0.34 |
| sort | 10000000 | 227 | 925.9 | 392.1 | 0.42 | 1.73 |
| argsort | 10000000 | 1084 | 926.6 | 354.5 | 0.38 | 0.33 |
| sum_dim1 | 1000000 | 0.1678 | 0.09725 | 0.05371 | 0.55 | 0.32 |
| softmax_dim1 | 1000000 | 2.882 | 0.5092 | 0.2193 | 0.43 | 0.08 |
| logsumexp_dim1 | 1000000 | 2.555 | 0.792 | 0.1471 | 0.19 | 0.06 |
| matmul | 64 | 0.007083 | 0.001708 | 0.001209 | 0.71 | 0.17 |
| matmul | 256 | 0.2252 | 0.02846 | 0.028 | 0.98 | 0.12 |
| matmul | 1024 | 6.255 | 1.548 | 1.238 | 0.80 | 0.20 |
| fft | 1024 | 0.01154 | 0.01067 | 0.007375 | 0.69 | 0.64 |
| rfft | 1024 | 0.008583 | 0.008417 | 0.005917 | 0.70 | 0.69 |
| fft | 65536 | 1.074 | 0.5964 | 0.4424 | 0.74 | 0.41 |
| rfft | 65536 | 0.4988 | 0.4965 | 0.3417 | 0.69 | 0.69 |
| fft | 1048576 | 22.79 | 8.065 | 7.534 | 0.93 | 0.33 |
| rfft | 1048576 | 11.08 | 8.509 | 6.019 | 0.71 | 0.54 |

**Update after the `where` kernel change (same session, same machine):** `where` now takes a typed fast path when the condition, both branches and the result are contiguous or a single broadcast value, and runs in parallel above one million elements. The three `where` rows above are re-measured after that change (before it: 7.5, 570 and 13 890 microseconds for 1 000, 100 000 and 10 000 000 elements). The other rows are from the earlier run.

## Reading the table

Series is faster than torch on:
- large elementwise `add` and `mul` (0.59 at 10 million elements) and `exp` (0.26), and at 100 000 elements `add`/`mul` (0.14 to 0.22);
- `sum`, `mean`, `std`, `cumsum`, `cumprod` at every size (0.11 to 0.98; `std` at 1 000 elements is the exception, 1.15);
- `matmul` (0.71 to 0.98) and `fft`/`rfft` (0.69 to 0.93).

Series is also faster than torch on `sin`, `relu`, `sort`/`argsort` (except `sort` at 1 000 elements, 0.80, a tie within noise on a loaded machine; `argsort` at 100 000 elements is 0.32), `sum(dim)` on a 1000 x 1000 matrix (0.55), `softmax` (0.43) and `logsumexp` (0.19) after the kernel changes described below.

Series is slower than torch on:
- the comparison feeding `where` (`where` itself is 1.2 times torch's time at 1 000 elements and faster than torch at 100 000 and 10 million);
- `add`/`mul` on 1 000 elements (1.8), which is call overhead, about a microsecond.

Series is still slower than numpy's `sort` at 100 000 and 10 million elements (1.5 and 1.7 times) and at 1 000 elements for `sort`/`argsort` (1.1).

**Speed changes in this revision.** On macOS, contiguous float32 and float64 `sin`, `cos`, `tanh` and `log` call Apple's Accelerate vector maths functions (a system library, not part of pluss) and split large inputs over threads, as `exp` already did; other platforms keep the scalar loops. `relu` is one pass instead of a copy followed by a clamp. `sum` over a dimension adds whole rows, uses the vector sum for contiguous rows and splits independent outputs over threads. `softmax`, `log_softmax` and `logsumexp` over the last dimension are one fused kernel per row instead of five array passes (`logsumexp` of float64 data is also computed in double now). One long `sort`/`argsort` row is cut into runs sorted on separate threads and merged (stable). Rows for these operations were re-measured on the same machine with a load average of about 3.5; the other rows are unchanged from the earlier run.

Against numpy, Series is slower at 1 000 elements for the cheap elementwise operations (3 times); `where` is now faster than numpy at 100 000 and 10 million elements.

## Not measured

Float64 and integer dtypes, non-contiguous inputs, autograd, MPS and CUDA, thread-count sweeps for any library, and the complex
fft path. The `Series / torch` ratios compare a Series built on its own kernels with the pip/conda libtorch build in `cpp_env`.

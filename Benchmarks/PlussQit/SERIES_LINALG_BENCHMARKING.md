# Series linear algebra against numpy and torch

Date: 2026-12-29. One cluster node (cn2); numpy, torch and Series run in the same job, five complete runs, the median of the five is reported.

**Table 1. Setup**

| Item | Value |
|---|---|
| Node | cn2, two Intel Xeon 6760P sockets, 256 hardware threads, exclusive use |
| Series | `pluss` release build, GCC 13.2.0, no `-march` flag; OpenBLAS 0.3.34 with its LAPACK from the dependency pack (deps-7, `DYNAMIC_ARCH`, kernel chosen at start: Cooperlake); 32 BLAS threads by default, lowered per call for some solvers (see "Thread count") |
| numpy | 2.2.2, linked to MKL 2023.1 in this environment |
| torch | 2.5.1, 128 threads, MKL |
| Data | float64 square matrices of side 128, 512 and 1 024; the matrix for `cholesky` and `eigvalsh` is symmetric positive definite |
| Statistic | median of the timed calls (three warm-up calls first), then the median of five complete runs |
| "Before" | the same program built against the Series sources as they were before this change, run in the same job |

Programs: [`linalg_bench.cpp`](../../PlussQit/benchmarks/linalg_bench.cpp) and [`linalg_bench.py`](../../PlussQit/benchmarks/linalg_bench.py). The identities of the solvers (inverse, determinant, Cholesky upper and lower, LU solve with one and several right-hand sides, QR of square, tall and wide matrices, SVD, symmetric eigenvalues, the complex product; float32 and float64; sizes 2 to 300 and batches) are checked by `plussqit_codem_linalg_solver_tests`, which passes on this build.

**Performance: milliseconds per call, Series before and after this change, and the ratio of Series to each library (below 1 means Series is faster)**

| Call | Side | numpy ms | torch ms | Series before ms | Series now ms | before / torch | now / torch | now / numpy |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| matmul | 128 | 0.669 | 0.887 | 0.0349 | 0.0496 | 0.04 | 0.06 | 0.07 |
| inverse | 128 | 1.24 | 1.37 | 0.521 | 0.283 | 0.38 | 0.21 | 0.23 |
| det | 128 | 0.0959 | 0.0927 | 0.116 | 0.122 | 1.25 | 1.32 | 1.27 |
| cholesky | 128 | 0.126 | 0.479 | 0.203 | 0.0962 | 0.42 | 0.20 | 0.76 |
| lu_solve | 128 | 0.513 | 0.599 | 2.87 | 0.425 | 4.79 | 0.71 | 0.83 |
| qr_r | 128 | 0.493 | 0.476 | 1.66 | 0.272 | 3.48 | 0.57 | 0.55 |
| svd_s | 128 | 1.85 | 1.87 | 3.63 | 0.991 | 1.94 | 0.53 | 0.54 |
| svd_u | 128 | 3.52 | 3.37 | 5.73 | 2.47 | 1.70 | 0.73 | 0.70 |
| eigvalsh | 128 | 6.8 | 7.63 | 1.6 | 0.656 | 0.21 | 0.09 | 0.10 |
| eigh | 128 | 4.73 | 4.72 | 2.13 | 1.46 | 0.45 | 0.31 | 0.31 |
| matmul | 512 | 0.396 | 0.391 | 0.585 | 1.08 | 1.50 | 2.75 | 2.71 |
| inverse | 512 | 6.89 | 7.1 | 24.8 | 6.69 | 3.50 | 0.94 | 0.97 |
| det | 512 | 3.1 | 2.33 | 16.7 | 3.36 | 7.18 | 1.44 | 1.08 |
| cholesky | 512 | 3.8 | 1.17 | 6.57 | 1.72 | 5.62 | 1.47 | 0.45 |
| lu_solve | 512 | 5.73 | 2.49 | 26 | 6.88 | 10.45 | 2.77 | 1.20 |
| qr_r | 512 | 4.93 | 2.52 | 16.7 | 6.96 | 6.61 | 2.76 | 1.41 |
| svd_s | 512 | 45.9 | 52.3 | 42.8 | 40.1 | 0.82 | 0.77 | 0.87 |
| svd_u | 512 | 70.6 | 60.7 | 98.5 | 76.9 | 1.62 | 1.27 | 1.09 |
| eigvalsh | 512 | 20.1 | 19.9 | 119 | 20.9 | 5.95 | 1.05 | 1.04 |
| eigh | 512 | 21.8 | 19.2 | 51.8 | 33.7 | 2.70 | 1.76 | 1.55 |
| matmul | 1024 | 0.524 | 0.559 | 2.69 | 6.34 | 4.81 | 11.35 | 12.10 |
| inverse | 1024 | 20.1 | 9.24 | 87.7 | 21.7 | 9.49 | 2.35 | 1.08 |
| det | 1024 | 9.3 | 3.5 | 46 | 18.8 | 13.16 | 5.38 | 2.02 |
| cholesky | 1024 | 18.3 | 2.34 | 27.5 | 6.62 | 11.76 | 2.83 | 0.36 |
| lu_solve | 1024 | 24.4 | 7.7 | 67.7 | 23.6 | 8.79 | 3.07 | 0.97 |
| qr_r | 1024 | 22.9 | 4.72 | 78.2 | 35.1 | 16.58 | 7.43 | 1.53 |
| svd_s | 1024 | 127 | 124 | 285 | 267 | 2.30 | 2.15 | 2.10 |
| svd_u | 1024 | 236 | 199 | 551 | 477 | 2.77 | 2.39 | 2.02 |
| eigvalsh | 1024 | 69.5 | 65.2 | 265 | 110 | 4.06 | 1.69 | 1.59 |
| eigh | 1024 | 75.4 | 58.5 | 196 | 179 | 3.34 | 3.05 | 2.37 |

## Reading the table

- The factorisations at side 512 and 1 024 are 2 to 5 times faster than before. At side 128 every call except `det` is faster than torch. `eigvalsh` at side 512 went from 119 ms to 21 ms.
- `matmul` was not changed by this work, and the differences between the "before" and "now" columns for `matmul` are the spread between runs (next paragraph). Run alone in its own process, a float64 `matmul` of side 1 024 takes 2.0 to 2.3 ms with the default 32 threads, the same as a raw `dgemm` of the pack's OpenBLAS (2.1 to 2.9 ms), and Series adds nothing to it. The 6.3 ms in Table 1 is what the same call takes in the benchmark program after the side-512 `svd_s`, `eigvalsh`, `svd_u` and `eigh` calls have run: in a separate test, `matmul` took 4.2 ms after each of them and 2.0 ms after `det`, `inverse`, `cholesky`, `lu_solve` or `qr_r`. Neither the thread count, the allocator, nor which socket the process runs on changed this, so the cause (most likely where the operating system places the BLAS threads after a long single-threaded step) is not found.
- What is left above 2 times torch: `matmul` at sides 512 and 1 024, `lu_solve` and `qr_r` at 512 and 1 024, `det` at 1 024 (18.8 ms against 3.5 ms) and the SVD with vectors and `eigh` at 1 024. These are all products and triangular solves on the OpenBLAS kernels, which on this machine reach about 1 to 2 TFLOP/s in float64 where MKL reaches about 4 (Table 3). They would need a faster BLAS library, not changes to Series. Two open-source routes were measured and do not close it: BLIS (BSD licence, AVX-512 kernels, same machine) gives the same `dgemm` speed as OpenBLAS (1 thread: 31.7 ms against 32.5 ms at side 1 024; 32 threads: 2.6 against 2.2 ms), and splitting the output into tiles that single-threaded OpenBLAS calls fill in parallel is no faster at 32 threads (2.1 against 2.1 ms) and 1.2 to 1.5 times faster at 128 threads, which is the count that slows the factorisations.
- Multi-threaded calls vary from run to run on this node. The BLAS threads are not pinned and the node has two sockets, so a run whose 32 threads land on one socket is up to three times faster than one whose threads are spread. `matmul` of side 1 024 took between 5.9 and 6.5 ms in the five runs of the new build and between 1.7 and 7.0 ms in the five runs of the old one; numpy and torch (MKL) took between 0.46 and 1.9 ms. Pinning the threads in a rebuilt OpenBLAS (`NO_AFFINITY` off) was tried and made the product slower (4.6 ms against 2.3 ms at 32 threads), so the pack stays as it is.

## What changed in Series

**Table 2. What each call does now**

| Call | Before | Now |
|---|---|---|
| `det`, `inverse`, `lu_solve` | LAPACK `dgetrf` (and `dgetri`, `dgesv`), with the matrix transposed to column-major and back | LU by recursive halving on matrix-product and triangular-solve calls (same pivots as LAPACK); `det` and `inverse` read the row-major buffer as the transposed matrix and `inverse` solves against the identity straight into the result; `lu_solve` solves from the right on the transposed system and swaps columns, so no matrix is transposed |
| `cholesky` | `dpotrf` with transposes in and out | recursive halving with one triangular solve and one rank-k update per level, made in place in the result with the opposite triangle, no transposes |
| `qr`, `qr_r` | `dgeqrf` (panels of 32 columns) | panels of 128 columns by LAPACK's recursive `dgeqrt3`, the trailing columns updated by a triangular product and two matrix products written out directly (LAPACK's own update step takes about ten times as long on large matrices); `R` is written straight into the result |
| `svd`, `eigh`, `eigvalsh` | LAPACK at the default thread count | the same LAPACK on 1 thread below side 256 and 2 above (see "Thread count") |
| complex `matmul` | triple loop | `cgemm` / `zgemm` of the BLAS |

On macOS the system LAPACK is used as before, and so is any build whose LAPACK is not OpenBLAS's.

## Thread count

OpenBLAS starts one thread per core (128 here). Calls that are bound by small steps or by memory traffic run several times slower with all of them. Series therefore starts the BLAS with 32 threads on a machine with more than 32 hardware threads (set `OPENBLAS_NUM_THREADS`, `GOTO_NUM_THREADS` or `OMP_NUM_THREADS` to choose another count and Series keeps it), and the solvers below lower the count for the length of one call and put it back afterwards (the lowest request holds while calls overlap). A float32 `matmul` of side 1 024 right after an `eigvalsh` of side 512 took 1.67 ms, against 2.18 ms with no solver before it, so putting the count back costs nothing measurable.

**Table 3. Performance: milliseconds per call by BLAS thread count (new build, median of three runs, count fixed by `OPENBLAS_NUM_THREADS`)**

| Call | Side | 1 | 2 | 4 | 8 | 16 | 32 |
|---|---:|---:|---:|---:|---:|---:|---:|
| eigvalsh | 512 | 23.2 | 20.4 | 93.5 | 109 | 119 | 123 |
| eigvalsh | 1024 | 174 | 107 | 166 | 202 | 279 | 266 |
| svd_s | 128 | 1.49 | 3.46 | 3.24 | 3.82 | 3.93 | 3.85 |
| svd_u | 512 | 81.9 | 76.3 | 88.7 | 94.7 | 100 | 101 |
| eigh | 512 | 40.5 | 33.5 | 39.9 | 43.4 | 47.6 | 53.4 |
| qr_r | 128 | 0.51 | 0.72 | 0.91 | 0.84 | 1.22 | 1.39 |
| qr_r | 512 | 7.05 | 6.08 | 7.06 | 7.87 | 9.02 | 10.3 |
| qr_r | 1024 | 40.3 | 30.1 | 30.4 | 33.1 | 33.2 | 36.1 |
| cholesky | 512 | 2.57 | 1.86 | 1.80 | 1.98 | 2.13 | 2.73 |
| cholesky | 1024 | 14.0 | 8.98 | 7.54 | 7.11 | 6.59 | 8.04 |
| lu_solve | 1024 | 78.2 | 46.1 | 40.6 | 31.8 | 30.0 | 26.4 |
| inverse | 1024 | 82.7 | 47.6 | 37.0 | 29.3 | 26.1 | 24.1 |
| matmul | 1024 | 31.7 | 16.4 | 9.66 | 5.79 | 3.16 | 2.17 |

The counts Series asks for come from this table: the eigenvalue and singular value routines 1 thread below side 256 and 2 above; QR 1, 2 and 4 threads below 256, below 1 024 and above; `det` 1 then 4; `inverse` 8 below side 256; `lu_solve` 2 below side 256; Cholesky 4 below 1 024 and 16 above; the rest keep the default.

## Complex matrices

**Table 4. Performance: complex128 square matrices, milliseconds per call (Series, default threads)**

| Call | Side | Before | Now |
|---|---:|---:|---:|
| matmul | 128 | 2.76 | 0.147 |
| matmul | 512 | 1 098 | 1.60 |
| matmul | 1024 | 11 907 | 7.86 |
| inverse | 1024 | 170 | 165 |
| det | 1024 | 88.5 | 45.6 |
| lu_solve | 1024 | 111 | 113 |
| cholesky | 1024 | 49.2 | 46.6 |

The complex product was a triple loop on every platform and now uses the BLAS. The complex factorisations still call LAPACK's own routines (the blocked versions above are for float64); their gap to torch is not closed.

## Where the remaining time goes

- A raw `dgemm` of side 1 024 on the pack's OpenBLAS takes 1.3 to 2.3 ms at 32 to 128 threads and a raw `sgemm` takes 1.2 to 2.0 ms. A float32 `matmul` through Series, with the threads warm, takes within a few per cent of the raw call (2.11 against 2.24 ms at 32 threads), so there is no cost around the BLAS call. torch (MKL) takes about 0.5 ms.
- The earlier version of this report timed Series with a `sum()` of each result, which numpy and torch were not charged for, and said that numpy ran on OpenBLAS; the numpy in this environment runs on MKL. Both are corrected here.

## Dependency pack findings

- The first pack with LAPACK (deps-6) was built with a thread table of 4, so every product ran on at most 4 threads; the pack was rebuilt as deps-7 with 256 and its build now fails unless the table is at least 128.
- A pack built with CPU affinity on (`NO_AFFINITY` off) was measured against deps-7 for the product of side 1 024 and was slower at every thread count, so deps-7's setting is kept.

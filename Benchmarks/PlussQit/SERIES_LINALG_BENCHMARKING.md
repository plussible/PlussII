# Series linear algebra against numpy and torch

Date: 2026-12-29. One cluster node; all three libraries run in the same job.

**Table 1. Setup**

| Item | Value |
|---|---|
| Node | cn3, two Intel Xeon 6760P sockets, 256 hardware threads, exclusive use |
| Series | `pluss` release build, GCC 13.2.0, no `-march` flag; OpenBLAS 0.3.34 with its LAPACK from the dependency pack (deps-7, `DYNAMIC_ARCH`, kernel chosen at start: Cooperlake), 32 BLAS threads by default |
| numpy | 2.2.2 (its own OpenBLAS) |
| torch | 2.5.1, 128 threads |
| Data | float64 square matrices of side 128, 512 and 1 024; the matrix for `cholesky` is symmetric positive definite |
| Statistic | median of the timed calls, then the median of three complete runs |

Programs: [`linalg_bench.cpp`](../../PlussQit/benchmarks/linalg_bench.cpp) and [`linalg_bench.py`](../../PlussQit/benchmarks/linalg_bench.py). The identities of the solvers (inverse, determinant, Cholesky, LU solve, QR, SVD, symmetric eigenvalues, in float32 and float64, sizes 2 to 129 and batches) are checked by `plussqit_codem_linalg_solver_tests`, which passes on this build.

**Performance: milliseconds per call and the ratio of Series to each library (below 1 means Series is faster)**

| Call | Side | numpy ms | torch ms | Series ms | Series / torch | Series / numpy |
|---|---:|---:|---:|---:|---:|---:|
| matmul | 128 | 0.201 | 0.238 | 0.0645 | 0.27 | 0.32 |
| inverse | 128 | 0.573 | 0.535 | 0.426 | 0.80 | 0.74 |
| det | 128 | 0.0965 | 0.0916 | 0.13 | 1.42 | 1.35 |
| cholesky | 128 | 0.126 | 0.271 | 0.154 | 0.57 | 1.22 |
| lu_solve | 128 | 0.595 | 0.564 | 1.36 | 2.41 | 2.28 |
| qr_r | 128 | 0.508 | 0.56 | 0.932 | 1.66 | 1.83 |
| svd_s | 128 | 2.72 | 2.74 | 2.21 | 0.80 | 0.81 |
| eigvalsh | 128 | 7.17 | 9.44 | 1.05 | 0.11 | 0.15 |
| matmul | 512 | 0.448 | 0.487 | 0.537 | 1.10 | 1.20 |
| inverse | 512 | 9.13 | 6.37 | 13.4 | 2.10 | 1.47 |
| det | 512 | 4.14 | 3.07 | 7.47 | 2.43 | 1.80 |
| cholesky | 512 | 6.56 | 1.75 | 4.67 | 2.68 | 0.71 |
| lu_solve | 512 | 10.0 | 4.5 | 12.9 | 2.86 | 1.29 |
| qr_r | 512 | 8.09 | 2.58 | 8.34 | 3.23 | 1.03 |
| svd_s | 512 | 102 | 107 | 32.7 | 0.31 | 0.32 |
| eigvalsh | 512 | 41.1 | 41.4 | 41.9 | 1.01 | 1.02 |
| matmul | 1024 | 0.834 | 0.697 | 1.77 | 2.53 | 2.12 |
| inverse | 1024 | 19.6 | 9.13 | 45.7 | 5.00 | 2.33 |
| det | 1024 | 10.7 | 5.47 | 21.4 | 3.91 | 1.99 |
| cholesky | 1024 | 18.1 | 2.43 | 23.2 | 9.56 | 1.29 |
| lu_solve | 1024 | 23.7 | 10.2 | 42.8 | 4.19 | 1.80 |
| qr_r | 1024 | 21.7 | 8.52 | 55.0 | 6.45 | 2.54 |

## Reading the table

- `svd_s` (singular values only) at side 512 takes about a third of the time of numpy and torch, and `eigvalsh` at side 128 about a seventh to a ninth: Series asks LAPACK for the values only and builds no vectors.
- `matmul` is faster than torch at side 128 and 2.5 times torch at side 1 024.
- The factorisations (`inverse`, `det`, `cholesky`, `lu_solve`, `qr_r`) at side 1 024 are 4 to 10 times torch and 1.3 to 2.5 times numpy. Series and numpy both run them on OpenBLAS, so most of the remaining gap to torch is the gap between the two LAPACK libraries.
- From run to run the Series time of a call moved by up to 1.8 times at side 128, 1.6 times at side 512 and 1.3 times at side 1 024; ratios close to 1 should be read as ties.

## Thread count

OpenBLAS starts one thread per core (128 on this node). With all of them, `inverse` and `lu_solve` at side 1 024 took 120 ms and 145 ms, and at side 128 they took 42 ms and 116 ms; at 32 threads they take 44 ms and 42 ms at side 1 024 and under 1.5 ms at side 128. The panel steps of an LU factorisation are small, and each one wakes every thread. `matmul` at side 1 024 takes about 0.5 ms longer at 32 threads than at 128. The library therefore sets 32 threads at start when the machine has more hardware threads, unless `OPENBLAS_NUM_THREADS`, `GOTO_NUM_THREADS` or `OMP_NUM_THREADS` is set. Switching the count around each large product was tried and was slower (7.5 ms against 2.0 ms for a float32 product of side 1 024), so it is not done.

## Dependency pack defect found by this run

The first pack with LAPACK (deps-6) was built with a thread table of 4 (`MAX_THREADS=4`, the cores of the machine that built it), so a product of side 1 024 ran at about 245 GFLOP/s whatever the thread setting. The pack was rebuilt as deps-7 with 256 threads, the pack build now fails unless the table is at least 128, and a plain `dgemm` of side 1 024 then runs at about 2 000 GFLOP/s.

# PlussQit benchmarks

- [Series against torch and numpy](SERIES_BENCHMARKING.md): elementwise, reduction, cumulative, sort, matmul and fft workloads (2026-12-29, run on the cluster). Programs: [`series_bench.cpp`](../../PlussQit/benchmarks/series_bench.cpp), [`series_bench.py`](../../PlussQit/benchmarks/series_bench.py).

- [Series linear algebra against numpy and torch](SERIES_LINALG_BENCHMARKING.md): `matmul`, `inverse`, `det`, `cholesky`, `lu_solve`, `qr_r`, `svd_s`, `svd_u`, `eigvalsh` and `eigh` at sides 128, 512 and 1 024, before and after the blocked factorisations on OpenBLAS with LAPACK (2026-12-29, run on the cluster). Programs: [`linalg_bench.cpp`](../../PlussQit/benchmarks/linalg_bench.cpp), [`linalg_bench.py`](../../PlussQit/benchmarks/linalg_bench.py).

- [Series against MATLAB](SERIES_MATLAB_BENCHMARKING.md): the same operations in MATLAB R2023a (2026-12-29, run on the cluster). Programs: [`series_vs_matlab.m`](../../PlussQit/benchmarks/series_vs_matlab.m), [`series_vs_matlab.py`](../../PlussQit/benchmarks/series_vs_matlab.py).

- [Timeline and Duration against numpy and pandas](TIMELINE_DURATION_CORRECTNESS.md): accuracy of 89 methods over tensors of rank 0 to 3 (10 043 cases over 14 zones). Programs: [`diff/timeline_diff.cpp`](../../PlussQit/benchmarks/diff/timeline_diff.cpp), [`diff/timeline_diff.py`](../../PlussQit/benchmarks/diff/timeline_diff.py).
- [Time zones in Timeline](TIMEZONE_DATABASE.md): the IANA database behind `Timeline` zones, with the readings the old four-zone engine got wrong.

Other benchmark sources are [`bench_ops.cpp`](../../PlussQit/benchmarks/bench_ops.cpp) and [`bench_torch_parity.cpp`](../../PlussQit/benchmarks/bench_torch_parity.cpp). Add measured reports here as `*_BENCHMARKING.md`, with commands, revision, environment, repetitions, and raw results. The presence of a benchmark source alone is not a measured performance claim.
- [Series gradient tape](SERIES_TAPE_BENCHMARKING.md): cost per recorded operation on one thread and taped work under `parfor`, with gradients checked bit for bit (2026-12-22).

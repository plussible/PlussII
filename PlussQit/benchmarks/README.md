# PlussQit benchmarks

- [Series against torch and numpy](SERIES_BENCHMARKING.md): elementwise, reduction, cumulative, sort, matmul and fft workloads (2026-12-15). Programs: [`series_bench.cpp`](series_bench.cpp), [`series_bench.py`](series_bench.py).

- [Series against MATLAB](SERIES_MATLAB_BENCHMARKING.md): the same operations in MATLAB R2025b (2026-12-15). Programs: [`series_vs_matlab.m`](series_vs_matlab.m), [`series_vs_matlab.py`](series_vs_matlab.py).

Other benchmark sources are [`bench_ops.cpp`](bench_ops.cpp) and [`bench_torch_parity.cpp`](bench_torch_parity.cpp). Add measured reports here as `*_BENCHMARKING.md`, with commands, revision, environment, repetitions, and raw results. The presence of a benchmark source alone is not a measured performance claim.

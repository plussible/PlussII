# PlussAI benchmarks

- [classic models against scikit-learn](CLASSIC_SKLEARN_BENCHMARKING.md): fit time, predict time and quality for the models that exist in both libraries. Programs: [`classic_bench.cpp`](classic_bench.cpp) and [`classic_vs_sklearn.py`](classic_vs_sklearn.py).
- [classic models against MATLAB](CLASSIC_MATLAB_BENCHMARKING.md): fit time, predict time and quality for the same models with the Statistics and Machine Learning Toolbox. Programs: [`classic_vs_matlab.m`](classic_vs_matlab.m), [`classic_vs_matlab.py`](classic_vs_matlab.py).
- [lymph over classic](LYMPH_OVERHEAD_BENCHMARKING.md): what the DataFrame layer costs in fit and predict time for the same model on the same rows. Program: [`lymph_overhead_bench.cpp`](lymph_overhead_bench.cpp).
- NodeK primitives against torch: [`../NodeK/parity/benchmark.py`](../NodeK/parity/benchmark.py) (no report written yet).

Reports are dated measurements on one machine, not parity claims. Rerun the commands in a report before quoting it.

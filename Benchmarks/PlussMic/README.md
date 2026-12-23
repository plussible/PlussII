# PlussMic benchmarks

- [Slot storage](SLOT_STORAGE_BENCHMARKING.md), with [raw output](../../PlussMic/benchmarks/slot_storage_benchmark_darwin_arm64_2026-11-29.txt) and [source](../../PlussMic/test/slot_storage_benchmark.cpp)
- [DataFrame operations](DATAFRAME_BENCHMARKING.md), with [runner](../../PlussMic/benchmarks/compare_dataframe_ops.py) and [result data](../../PlussMic/benchmarks/latest_dataframe_ops.json)
- [pandas Series and DataFrame](PANDAS_PARITY_BENCHMARKING.md): accuracy and speed of 40 calls, with [inputs and runner](../../PlussMic/benchmarks/pandas_parity/run.py), [PlussMic program](../../PlussMic/benchmarks/pandas_parity/bench.cpp), [report generator](../../PlussMic/benchmarks/pandas_parity/report.py) and [result data](../../PlussMic/benchmarks/pandas_parity/results.json)

Add future measured reports as `*_BENCHMARKING.md` beside their inputs and raw results.

# DataFrame Benchmark Results

This gate compares equivalent PlussMic and pandas workloads for alignment,
grouping, key unification, wide-to-long reshaping, fixed windows, and covariance.
It is a reproducible engineering benchmark, not a claim that the two runtimes
have identical allocation, caching, or process-startup behavior.

## Reproduce

```bash
env -u PLUSS_DEPS tool/pluss build plussmic_table_gap_benchmark --build-dir build_bench
python3 PlussMic/benchmarks/compare_dataframe_ops.py \
  --pluss-binary build_bench/bin/plussmic_table_gap_benchmark \
  --rows 1000000 \
  --output PlussMic/benchmarks/latest_dataframe_ops.json
```

## Latest million-case run

The run used pandas 2.2.3 and numpy 2.2.2 with Python 3.12.9, on an exclusive
node of the ARC cluster (Intel Xeon Gold 6338, 2 sockets of 32 cores, 64 cores
and 503 GB of memory, Linux x86_64), with PlussMic built by GCC 13.3.0 through
`pluss`. No other job ran on the node. PlussMic uses the 64 cores where a call
can spread over them, and pandas uses one core for most of these calls, so the
ratios depend on the core count. Unification was capped at 100,000 input cases
per side because the repeated-key fixture produces 10 million joined rows.

**Table 1. Performance: DataFrame operations, PlussMic against pandas, 1,000,000 cases**

| Operation | PlussMic | pandas | PlussMic divided by pandas |
| --- | ---: | ---: | ---: |
| Alignment | 42.93 ms | 59.00 ms | 0.73 |
| Grouping | 23.52 ms | 15.98 ms | 1.47 |
| Unification | 836.00 ms | 448.94 ms | 1.86 |
| Reshaping | 56.66 ms | 79.42 ms | 0.71 |
| Moving mean | 24.98 ms | 39.74 ms | 0.63 |
| Covariance | 16.83 ms | 71.97 ms | 0.23 |

A ratio below 1 means PlussMic took less time than pandas. The covariance, moving
mean, reshaping and alignment calls are faster than pandas on this node; grouping
and unification are slower, at 1.5 and 1.9 times. Unification is the slowest
of the six against pandas.

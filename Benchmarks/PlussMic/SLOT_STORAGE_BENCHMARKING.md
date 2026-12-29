# Slot storage benchmark

Measured on 2026-12-29 on an exclusive node of the ARC cluster (Intel Xeon Gold 6338,
64 cores, 503 GB of memory, Linux x86_64), Release build, GCC 13.3.0, built with
`pluss`. No other job ran on the node. The benchmark source is
`PlussMic/test/slot_storage_benchmark.cpp`; the complete five-repeat 100,000-cell
CSV output is in `slot_storage_benchmark_linux_x86_64_2026-12-29.txt`.

Run from the repository root:

```sh
env -u PLUSS_DEPS tool/pluss build plussmic_slot_storage_benchmark --build-dir build_bench
build_bench/bin/plussmic_slot_storage_benchmark 100000 5 all
build_bench/bin/plussmic_slot_storage_benchmark 31 11 mixed
build_bench/bin/plussmic_slot_storage_benchmark 32 11 mixed
```

The first argument is the number of cells, the second is the number of repeats,
and the optional third argument selects one mix instead of `all`. Each timing
and byte count below is the median of five repeats. The source vector is built
outside each timed comparison. `variant_vector` copies that vector; `slot_packed`
constructs a Slot from the same input. `slot_materialized` constructs a Slot and
calls `values()`, which replaces its packed buffers with a direct value vector.
Cold access probes 4,096 distinct positions, warm access repeats those positions,
and the scan reads every position. `owned_retained_bytes` is measured separately
with freshly created cells moved into each representation, so their payload is
included. Other retained-memory columns measure the *additional* live bytes
while the common source vector remains alive. macOS uses the default malloc
zone's `size_in_use`; Linux uses `mallinfo2` (the heap plus the large blocks that
glibc maps on their own, with `mallinfo` on a glibc older than 2.33), and Windows
reports process private bytes. These are process-level estimates, not exact deep sizes.

## 100,000-cell result

**Table 1. Performance: Slot storage layouts, direct vector against packed Slot, 100,000 cells**

| Cell mix | Owned memory, direct / packed | Construction, direct / packed | Cold reads, direct / packed | Warm reads, direct / packed | Full scan, direct / packed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Numeric | 73.53 / 1.76 MiB | 9.60 / 32.62 ms | 0.037 / 2.218 ms | 0.026 / 0.153 ms | 0.58 / 56.57 ms |
| Text | 63.33 / 4.76 MiB | 8.32 / 16.52 ms | 0.025 / 1.631 ms | 0.010 / 0.092 ms | 0.52 / 38.20 ms |
| Numeric with nulls | 70.52 / 1.76 MiB | 16.52 / 36.56 ms | 0.025 / 2.104 ms | 0.012 / 0.177 ms | 0.51 / 54.68 ms |
| Numeric and text | 68.28 / 3.26 MiB | 13.66 / 25.37 ms | 0.024 / 2.103 ms | 0.012 / 0.166 ms | 0.51 / 54.05 ms |
| Mostly numeric | 72.36 / 2.26 MiB | 16.33 / 33.91 ms | 0.025 / 2.291 ms | 0.012 / 0.182 ms | 0.51 / 58.70 ms |
| Numeric, text, time, duration, null | 65.22 / 3.51 MiB | 14.11 / 28.78 ms | 0.025 / 3.403 ms | 0.012 / 0.169 ms | 0.51 / 85.54 ms |

For the mixed case, packed Slot owns about 3.51 MiB before reads, versus
65.22 MiB for a direct vector. The first 4,096 scattered
reads take about 3.40 ms on packed Slot versus 0.025 ms on the vector. After
those reads, the packed Slot's additional live allocation grows from 3.51 to
6.43 MiB. Repeated reads still pay the hash cache lookup: 0.169 versus 0.012
ms. After all cells have been read, the packed Slot's live-memory delta beyond
the common source is 75.76 MiB; the direct copy's delta is 41.96 MiB. The
packed representation therefore loses its memory advantage for full scalar
traversal. Materializing
`values()` up front also costs more than starting with a direct vector: for the
mixed case its construction plus materialization takes 108.18 ms and retains
69.15 MiB as an owned value.

## Current decision

Keep both representations. Packed storage is useful when large Slots undergo
bulk operations without scalar traversal; existing 100,000-cell fill and cast
measurements in `PARITY_AUDIT.md` improved under that path. Direct values are
better for repeated per-cell inspection. The current 32-cell switch remains a
provisional policy, not a measured universal crossover: at 31 mixed cells the
direct Slot and vector each retain about 17 KiB; at 32 the packed Slot retains
about 1.2 KiB but requires extra construction and first-read work. The absolute
times there are only microseconds, so this boundary needs workload-based tuning
before changing it. No public `Slot::Value` type or storage policy changed as
a result of this benchmark.

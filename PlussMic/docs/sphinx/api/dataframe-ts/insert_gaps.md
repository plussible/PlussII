<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7eabd41c00b2 -->

# DataFrameTsAccessor::insert_gaps

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::insert_gaps(std::string_view freq, std::int64_t step = 1) const
DataFrame DataFrameTsAccessor::insert_gaps(std::string_view time_feature, std::string_view freq, std::int64_t step = 1) const
```

## What It Does

Builds a regular grid of ticks (using the same frequency bucketing as
[`resample()`](resample.md)) spanning this accessor's own time range, then
reindexes every bound feature onto that grid with `TsAlignMode::Exact` — a thin
wrapper over [`align_to()`](align_to.md). Any tick in the grid that has no exact
match in the source data comes back `NULL`; unlike [`asfreq()`](asfreq.md), no
aggregation and no gap-filling happen here — this method only ever inserts
missing rows, it never combines or fills them.

- `insert_gaps(freq, step)` is exactly
  `align_to(bins.labels, TsAlignMode::Exact)`, where `bins` comes from the same
  `resample_bins`-style bucketing [`resample()`](resample.md) uses — see that
  method for the full frequency-string grammar.
- No aggregation happens here even if a bucket somehow contained more than one
  source tick at the exact same instant — use [`resample()`](resample.md) if
  values need combining.
- `DataFrame::ts()`/`ts(options)` auto-bind only the numeric `Series` columns on
  the calling frame; a named `Timeline`/`TimeIndex` column meant for
  `time_feature` is simply skipped rather than rejected, so a frame can carry
  both value features and a named time-axis column at once (Example 2).
- The `time_feature` overload consumes that column purely as an alignment key —
  it does not appear in the output, which instead takes the regular grid as its
  new case labels.

## Parameters

**freq** (`std::string_view`)

The bucket frequency defining the regular grid — same calendar/frequency string
convention as [`resample()`](resample.md).

**step** (`std::int64_t`, default `1`)

A frequency multiplier, exactly as in [`resample()`](resample.md).

**time_feature** (`std::string_view`, one overload)

An explicit feature name supplying the time axis, instead of this accessor's case
labels or `TsOptions.axis`.

## Returns

`DataFrame`
    A new frame with one row per tick of the regular grid, `NULL` wherever the
    source data had no exact match.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Insert a missing calendar day as an explicit `NULL` row.

<!-- example: table/reference/dataframe_ts/insert_gaps_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto out = readings.ts().insert_gaps("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | value
------------------
2024-01-01 | 100  
2024-01-02 | 102  
2024-01-04 | 110  
------------------
[3 cs x 1 feat]
==================
           | value
------------------
2024-01-01 | 100  
2024-01-02 | 102  
2024-01-03 | NULL 
2024-01-04 | 110  
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The `time_feature` overload, sourcing the time axis from a named column instead of case labels.

<!-- example: table/reference/dataframe_ts/insert_gaps_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings_named = DataFrame(
      {{"reading_time", Shelf(pluss::make_timeline({
            "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"}))},
       {"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}});
  std::cout << readings_named; std::cout << "\n";

  auto out2 = readings_named.ts().insert_gaps("reading_time", "D");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | reading_time  value
--------------------------
0    | 2024-01-01    100  
1    | 2024-01-02    102  
2    | 2024-01-04    110  
--------------------------
[3 cs x 2 feat]
==================
           | value
------------------
2024-01-01 | 100  
2024-01-02 | 102  
2024-01-03 | NULL 
2024-01-04 | 110  
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts/insert_gaps_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"})));
  DataFrame bad;
  try {
    auto out = bad.ts().insert_gaps("D");
  } catch (const pluss::Error& e) {
    std::cout << "insert_gaps: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
insert_gaps: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::align_to`](align_to.md): the reindex primitive this
  method wraps with a frequency-derived grid.
- [`DataFrameTsAccessor::asfreq`](asfreq.md): the aggregating, gap-filling
  counterpart — reach for that instead when buckets may contain more than one
  observation or gaps should be filled rather than left `NULL`.
- [`DataFrameTsAccessor::resample`](resample.md): the bucketing convention this
  method's regular grid is built from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gt.html">
    <span class="label">Previous</span>
    <span class="title">gt</span>
  </a>
  <a class="next-link" href="lag.html">
    <span class="label">Next</span>
    <span class="title">lag</span>
  </a>
</div>


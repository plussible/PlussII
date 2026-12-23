<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 98f31c4a59f7 -->

# DataFrameTsResampler::asfreq

[Back to DataFrameTsResampler API Reference](../../dataframe_ts_resampler_api_reference)

## Signature

```cpp
DataFrame DataFrameTsResampler::asfreq(std::optional<double> fill_value = std::nullopt) const
```

## What It Does

Reindexes the original (unaggregated) rows onto the regular grid produced by
[`DataFrameTsAccessor::resample()`](../dataframe-ts/resample.md), using
[`TsAlignMode::Exact`](../dataframe-ts/align_to.md) tick matching — a grid tick
keeps its source value only if a source observation lands on that exact tick;
otherwise it's `NULL`. This is unlike [`mean()`](mean.md)/[`sum()`](sum.md)/etc.,
which aggregate every observation *within* each bucket; `asfreq()` only ever
keeps a value that already sat precisely on a bucket boundary.

If `fill_value` is supplied, every grid tick that did **not** get an exact match
is replaced by that single constant instead of `NULL` — the same constant for
every gap, regardless of position.

- `asfreq()` is a thin wrapper over
  [`DataFrameTsAccessor::align_to`](../dataframe-ts/align_to.md) with
  `TsAlignMode::Exact` — see that page for the full tick-matching contract.
- Unlike [`ffill()`](ffill.md)/[`bfill()`](bfill.md)/[`nearest()`](nearest.md),
  `asfreq()` never borrows a neighboring observation's value — a gap tick is
  either `NULL` or the single supplied `fill_value`, never a nearby real reading.

## Parameters

**fill_value** (`std::optional<double>`, default `std::nullopt`)

A constant substituted for every non-exact-match grid tick. Leave as
`std::nullopt` to keep those ticks `NULL`.

## Returns

`DataFrame`
    One row per tick in the regular grid, with only exact matches (or the
    supplied `fill_value`) populated.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Reindex a 3-point series onto its own daily grid.

<!-- example: table/reference/dataframe_ts_resample/asfreq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto out = readings.ts().resample("D").asfreq();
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
2024-01-05 | 110  
------------------
[3 cs x 1 feat]
==================
           | value
------------------
2024-01-01 | 100  
2024-01-02 | 102  
2024-01-03 | NULL 
2024-01-04 | NULL 
2024-01-05 | 110  
------------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 2

Same reindex, with a fill value for the gaps.

<!-- example: table/reference/dataframe_ts_resample/asfreq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  auto out2 = readings.ts().resample("D").asfreq(0.0);
  std::cout << out2; std::cout << "\n";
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
2024-01-03 | 0    
2024-01-04 | 0    
2024-01-05 | 110  
------------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts_resample/asfreq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  DataFrame bad;
  try {
    auto out = bad.ts().resample("D").asfreq();
  } catch (const pluss::Error& e) {
    std::cout << "asfreq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
asfreq: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsResampler::ffill`](ffill.md), [`DataFrameTsResampler::bfill`](bfill.md),
  [`DataFrameTsResampler::nearest`](nearest.md): the other reindex modes, powered
  by `TsAlignMode::Backward`/`Forward`/`Nearest` respectively.
- [`DataFrameTsAccessor::align_to`](../dataframe-ts/align_to.md): the underlying
  operation and its four alignment modes.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>


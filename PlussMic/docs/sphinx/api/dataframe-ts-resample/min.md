<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 642a420049e0 -->

# DataFrameTsResampler::min

[Back to DataFrameTsResampler API Reference](../../dataframe_ts_resampler_api_reference)

## Signature

```cpp
DataFrame DataFrameTsResampler::min() const
```

## What It Does

Aggregates every bucket built by [`DataFrameTsAccessor::resample()`](../dataframe-ts/resample.md)
with the minimum of its observations. Equivalent to
`accessor.resample(freq/options, ResampleOp::Min)`. A bucket with zero
observations produces `NULL`.

- Every bucket in the contiguous grid between the data's minimum and maximum tick
  appears, even ones with zero observations.
- `min()` on an empty bucket is `NULL`; compare with [`sum()`](sum.md) and
  [`count()`](count.md), which produce `0` for the same empty bucket instead.

## Parameters

`None`

## Returns

`DataFrame`
    One row per bucket in the regular grid, each feature replaced by its bucket
    minimum.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Daily minimum, including an empty bucket.

<!-- example: table/reference/dataframe_ts_resample/min_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({10.0, 20.0, 30.0, 5.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T08:00:00Z", "2024-01-01T20:00:00Z",
          "2024-01-03T10:00:00Z", "2024-01-03T15:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto out = readings.ts().resample("D").min();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
                    | value
---------------------------
2024-01-01 08:00:00 | 10   
2024-01-01 20:00:00 | 20   
2024-01-03 10:00:00 | 30   
2024-01-03 15:00:00 | 5    
---------------------------
[4 cs x 1 feat]
==================
           | value
------------------
2024-01-01 | 10   
2024-01-02 | NaN  
2024-01-03 | 5    
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts_resample/min_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({10.0, 20.0, 30.0, 5.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T08:00:00Z", "2024-01-01T20:00:00Z",
          "2024-01-03T10:00:00Z", "2024-01-03T15:00:00Z"})));
  DataFrame bad;
  try {
    auto out = bad.ts().resample("D").min();
  } catch (const pluss::Error& e) {
    std::cout << "min: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
min: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->


## See Also

- [`DataFrameTsResampler::max`](max.md), [`DataFrameTsResampler::mean`](mean.md),
  [`DataFrameTsResampler::sum`](sum.md),
  [`DataFrameTsResampler::first`](first.md), [`DataFrameTsResampler::last`](last.md),
  [`DataFrameTsResampler::count`](count.md): the other bucket aggregates.
- [`DataFrameTsAccessor::resample`](../dataframe-ts/resample.md): the entry point
  that produces this accessor, and the full frequency-string grammar.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mean.html">
    <span class="label">Previous</span>
    <span class="title">mean</span>
  </a>
  <a class="next-link" href="nearest.html">
    <span class="label">Next</span>
    <span class="title">nearest</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7ea082083f4b -->

# DataFrameTsResampler::first

[Back to DataFrameTsResampler API Reference](../../dataframe_ts_resampler_api_reference)

## Signature

```cpp
DataFrame DataFrameTsResampler::first() const
```

## What It Does

Aggregates every bucket built by [`DataFrameTsAccessor::resample()`](../dataframe-ts/resample.md)
with its earliest observation (in original tick order). Equivalent to
`accessor.resample(freq/options, ResampleOp::First)`. A bucket with zero
observations produces `NULL`.

- Every bucket in the contiguous grid between the data's minimum and maximum tick
  appears, even ones with zero observations.
- `first()` on an empty bucket is `NULL`; compare with [`sum()`](sum.md) and
  [`count()`](count.md), which produce `0` for the same empty bucket instead.

## Parameters

`None`

## Returns

`DataFrame`
    One row per bucket in the regular grid, each feature replaced by the value
    of its bucket's earliest observation.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Daily first-value, including an empty bucket.

<!-- example: table/reference/dataframe_ts_resample/first_1.cpp -->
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

  auto out = readings.ts().resample("D").first();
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
2024-01-03 | 30   
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts_resample/first_2.cpp -->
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
    auto out = bad.ts().resample("D").first();
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
first: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->


## See Also

- [`DataFrameTsResampler::last`](last.md), [`DataFrameTsResampler::min`](min.md),
  [`DataFrameTsResampler::max`](max.md), [`DataFrameTsResampler::mean`](mean.md),
  [`DataFrameTsResampler::sum`](sum.md), [`DataFrameTsResampler::count`](count.md):
  the other bucket aggregates.
- [`DataFrameTsAccessor::resample`](../dataframe-ts/resample.md): the entry point
  that produces this accessor, and the full frequency-string grammar.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="last.html">
    <span class="label">Next</span>
    <span class="title">last</span>
  </a>
</div>


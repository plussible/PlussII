<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 54dc8cc06f06 -->

# DataFrameTsAccessor::rolling_block

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::rolling_block(pluss::RangeView<std::int64_t> windows, const TsRollingBlockOptions& options = {}) const
```

## What It Does

Computes several rolling-window statistics, over several window sizes, of the
accessor's (single) bound feature in one call — each combination becomes its own
output column, named `"roll_{stat}_w{window}"` (for example `"roll_mean_w2"`).
Requires exactly one feature to be bound.

- Each `(window, statistic)` combination becomes its own column — with several
  window sizes and several enabled statistics, the output can grow quickly
  (`windows.size() * (number of enabled statistics)` columns).
- Column names are fixed to the `"roll_{stat}_w{window}"` pattern and aren't
  customizable from this method directly.
- `min_periods` (default `1`) is shared across every window size and statistic in
  the call — there's no way to vary it per window size in one `rolling_block()`
  call.
- Requires exactly one bound feature; narrow with
  [`features()`](../dataframe/features.md) first if the source frame has more than
  one.

## Parameters

**windows** (`pluss::RangeView<std::int64_t>`)

The window sizes to compute, in the order given. Must not be empty.

**options** (`const TsRollingBlockOptions&`)

Which statistics to compute for every window size, and the shared `min_periods`:

- **`include_mean`** (`bool`, default `true`)
- **`include_std`** (`bool`, default `true`)
- **`include_min`** (`bool`, default `false`)
- **`include_max`** (`bool`, default `false`)
- **`include_sum`** (`bool`, default `false`)
- **`include_var`** (`bool`, default `false`)
- **`min_periods`** (`std::int64_t`, default `1`)

## Returns

`DataFrame`
    A new frame with one column per requested `(window, included statistic)`
    combination, same case labels as the accessor's bound feature.

## Practical Examples

### Example 1

The default statistics (mean and standard deviation) for one window size.

<!-- example: table/reference/dataframe_ts/rolling_block_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out = readings.features({"load"}).ts().rolling_block({2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================================
     | load_roll_mean_w2  load_roll_std_w2
------------------------------------------
0    | 10                 NaN             
1    | 15                 7.071067812     
2    | 17.5               3.535533906     
3    | 22.5               10.60660172     
------------------------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_ts/rolling_block_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({4, 3, 2, 1}))},
      {"load",      Shelf(pluss::make_series({30.0, 15.0, 20.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().rolling_block({2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================================
     | load_roll_mean_w2  load_roll_std_w2
------------------------------------------
0    | 30                 NaN             
1    | 22.5               10.60660172     
2    | 17.5               3.535533906     
3    | 15                 7.071067812     
------------------------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_ts/rolling_block_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({2, 3, 4, 1}))},
      {"load",      Shelf(pluss::make_series({20.0, 15.0, 30.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().rolling_block({2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================================
     | load_roll_mean_w2  load_roll_std_w2
------------------------------------------
0    | 20                 NaN             
1    | 17.5               3.535533906     
2    | 22.5               10.60660172     
3    | 20                 14.14213562     
------------------------------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::rolling`](rolling.md): the single-window, single-statistic
  building block this method computes several combinations of at once.
- [`DataFrameTsAccessor::lag_block`](lag_block.md): the equivalent "several at once"
  pattern for lags instead of rolling statistics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rolling.html">
    <span class="label">Previous</span>
    <span class="title">rolling</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>


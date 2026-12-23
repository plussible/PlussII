<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3858de4a14f5 -->

# DataFrameTsAccessor::lag_block

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::lag_block(pluss::RangeView<std::int64_t> lags) const
```

## What It Does

Computes several [`lag()`](lag.md) shifts of the accessor's (single) bound feature
at once, each as its own output column named `"lag" + <lag value>`. Requires at
least one lag, and requires exactly one feature to be bound (since every output
column is derived from that one feature's raw values).

- Each requested lag becomes its own output column, letting you compare several lag
  depths of the same feature side by side in one call, rather than calling
  [`lag()`](lag.md) repeatedly and combining the results yourself.
- Output columns are always named `"lag" + <value>` — there's no way to customize
  the column names from this method directly.
- Requires exactly one bound feature; narrow with
  [`features()`](../dataframe/features.md) first if the source frame has more than
  one.

## Parameters

**lags** (`pluss::RangeView<std::int64_t>`)

The lag distances to compute, in the order given. Must not be empty.

## Returns

`DataFrame`
    A new frame with one column per requested lag (named `"lag1"`, `"lag2"`, and so
    on), same case labels as the accessor's bound feature.

## Practical Examples

### Example 1

Compute two lags of the same feature at once.

<!-- example: table/reference/dataframe_ts/lag_block_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out = readings.features({"load"}).ts().lag_block({1, 2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | load_lag1  load_lag2
---------------------------
0    | NULL       NULL     
1    | 10         NULL     
2    | 20         10       
3    | 15         20       
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_ts/lag_block_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({4, 3, 2, 1}))},
      {"load",      Shelf(pluss::make_series({30.0, 15.0, 20.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().lag_block({1, 2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | load_lag1  load_lag2
---------------------------
0    | NULL       NULL     
1    | 30         NULL     
2    | 15         30       
3    | 20         15       
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_ts/lag_block_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({2, 3, 4, 1}))},
      {"load",      Shelf(pluss::make_series({20.0, 15.0, 30.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().lag_block({1, 2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | load_lag1  load_lag2
---------------------------
0    | NULL       NULL     
1    | 20         NULL     
2    | 15         20       
3    | 30         15       
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::lag`](lag.md): the single-lag building block this method
  computes several of at once.
- [`DataFrameTsAccessor::rolling_block`](rolling_block.md): the equivalent "several
  at once" pattern for rolling window statistics instead of lags.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lag.html">
    <span class="label">Previous</span>
    <span class="title">lag</span>
  </a>
  <a class="next-link" href="le.html">
    <span class="label">Next</span>
    <span class="title">le</span>
  </a>
</div>


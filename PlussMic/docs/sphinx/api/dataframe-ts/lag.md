<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8c8582289a30 -->

# DataFrameTsAccessor::lag

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::lag(std::int64_t periods = 1) const
```

## What It Does

Shifts every bound feature `periods` rows forward: `out[i] = x[i - periods]` where
that index is in bounds, `NULL` otherwise. A negative `periods` delegates to
[`lead()`](lead.md) with the sign flipped.

- `lag(periods)` with a negative `periods` is exactly `lead(-periods)` — the two
  methods share one implementation, differing only in shift direction.
- The result keeps the accessor's original case labels; nothing is dropped or
  re-indexed.

## Parameters

**periods** (`std::int64_t`, default `1`)

The number of rows to shift forward. Negative values behave as
[`lead(-periods)`](lead.md) instead.

## Returns

`DataFrame`
    A new frame, same shape and case labels as the accessor's bound features, with
    each feature lagged by `periods` rows.

## Practical Examples

### Example 1

Lag a numeric feature by one row.

<!-- example: table/reference/dataframe_ts/lag_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out = readings.features({"load"}).ts().lag(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | NULL
1    | 10  
2    | 20  
3    | 15  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_ts/lag_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({4, 3, 2, 1}))},
      {"load",      Shelf(pluss::make_series({30.0, 15.0, 20.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().lag(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | NULL
1    | 30  
2    | 15  
3    | 20  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_ts/lag_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({2, 3, 4, 1}))},
      {"load",      Shelf(pluss::make_series({20.0, 15.0, 30.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().lag(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | NULL
1    | 20  
2    | 15  
3    | 30  
-----------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::lead`](lead.md): the mirror-image shift.
- [`DataFrameTsAccessor::lag_block`](lag_block.md): computing several lags of the
  same feature at once, each as its own output column.
- [`DataFrame::shift`](../dataframe/shift.md): the equivalent top-level operation
  outside the `ts()` accessor.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="insert_gaps.html">
    <span class="label">Previous</span>
    <span class="title">insert_gaps</span>
  </a>
  <a class="next-link" href="lag_block.html">
    <span class="label">Next</span>
    <span class="title">lag_block</span>
  </a>
</div>


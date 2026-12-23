<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db7ac8bd4b7b -->

# DataFrameTsAccessor::lead

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::lead(std::int64_t periods = 1) const
```

## What It Does

Shifts every bound feature `periods` rows backward: `out[i] = x[i + periods]` where
that index is in bounds, `NULL` otherwise. A negative `periods` delegates to
[`lag()`](lag.md) with the sign flipped.

- `lead(periods)` with a negative `periods` is exactly `lag(-periods)` — the two
  methods share one implementation, differing only in shift direction.
- The result keeps the accessor's original case labels; nothing is dropped or
  re-indexed.

## Parameters

**periods** (`std::int64_t`, default `1`)

The number of rows to shift backward. Negative values behave as
[`lag(-periods)`](lag.md) instead.

## Returns

`DataFrame`
    A new frame, same shape and case labels as the accessor's bound features, with
    each feature led by `periods` rows.

## Practical Examples

### Example 1

Lead a numeric feature by one row.

<!-- example: table/reference/dataframe_ts/lead_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out = readings.features({"load"}).ts().lead(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | 20  
1    | 15  
2    | 30  
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_ts/lead_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({4, 3, 2, 1}))},
      {"load",      Shelf(pluss::make_series({30.0, 15.0, 20.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().lead(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | 15  
1    | 20  
2    | 10  
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_ts/lead_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({2, 3, 4, 1}))},
      {"load",      Shelf(pluss::make_series({20.0, 15.0, 30.0, 10.0}))},
  });

  auto out = readings.features({"load"}).ts().lead(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | load
-----------
0    | 15  
1    | 30  
2    | 10  
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::lag`](lag.md): the mirror-image shift.
- [`DataFrame::shift`](../dataframe/shift.md): the equivalent top-level operation
  (a negative `shift` argument corresponds to a lead) outside the `ts()` accessor.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="le.html">
    <span class="label">Previous</span>
    <span class="title">le</span>
  </a>
  <a class="next-link" href="log_returns.html">
    <span class="label">Next</span>
    <span class="title">log_returns</span>
  </a>
</div>


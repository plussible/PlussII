<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b3dc40f00687 -->

# DataFrameTsWindowAccessor::min

[Back to DataFrameTsWindowAccessor API Reference](../../dataframe_ts_window_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsWindowAccessor::min(std::string_view value_feature = {}) const
```

## What It Does

Computes, **once per group**, the minimum of `value_feature` over the trailing
duration-length window ending at that group's own most recent time-axis value (or
an explicit `TsOptions.anchor`, if one was set) — the same per-group trailing
window [`sum()`](sum.md) uses, with `Min` in place of `Sum`. See
[`sum()`](sum.md) for the full setup requirements (`TsOptions.group`, window
closure, anchoring).

- See [`sum()`](sum.md) for the full window, closure, and anchoring rules — they
  apply identically here.
- A group whose window ends up with zero observations produces `NULL`.

## Parameters

**value_feature** (`std::string_view`, default empty)

The feature to minimize. May be omitted only if exactly one feature is currently
bound on the accessor.

## Returns

`DataFrame`
    One row per distinct group, with a group-key column (or columns) and a
    `"min_" + value_feature` column.

## Practical Examples

### Example 1

The minimum of each sensor's readings over the trailing 2 days ending at that sensor's own last reading — the same dataset as [`sum()`](sum.md).

<!-- example: table/reference/dataframe_ts_window/min_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sensor_id", Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B"}))},
       {"value",     Shelf(pluss::make_series({10.0, 20.0, 15.0, 5.0, 8.0, 12.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-04T00:00:00Z",
          "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z", "2024-01-06T00:00:00Z"})));

  auto groups = readings.features("sensor_id");
  auto out = readings.features({"value"}).ts({.group = groups}).window("2d").min();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | sensor_id  min_value
---------------------------
0    | A          15       
1    | B          8        
---------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Pass `value_feature` explicitly when more than one feature is bound on the accessor.

<!-- example: table/reference/dataframe_ts_window/min_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sensor_id", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
       {"temp",      Shelf(pluss::make_series({10.0, 20.0, 5.0, 8.0}))},
       {"humidity",  Shelf(pluss::make_series({40.0, 42.0, 55.0, 50.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z",
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto groups = readings.features("sensor_id");
  auto out = readings.features({"temp", "humidity"}).ts({.group = groups}).window("2d").min("humidity");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
======================================
           | sensor_id  temp  humidity
--------------------------------------
2024-01-01 | A          10    40      
2024-01-02 | A          20    42      
2024-01-01 | B          5     55      
2024-01-02 | B          8     50      
--------------------------------------
[4 cs x 3 feat]
==============================
     | sensor_id  min_humidity
------------------------------
0    | A          40          
1    | B          50          
------------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_ts_window/min_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sensor_id", Shelf(pluss::make_note({"B", "B", "B", "A", "A", "A"}))},
       {"value",     Shelf(pluss::make_series({12.0, 8.0, 5.0, 15.0, 20.0, 10.0}))}},
      Shelf(pluss::make_timeline({"2024-01-06T00:00:00Z", "2024-01-05T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-01T00:00:00Z"})));

  auto groups = readings.features("sensor_id");
  auto out = readings.features({"value"}).ts({.group = groups}).window("2d").min();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | sensor_id  min_value
---------------------------
0    | B          8        
1    | A          15       
---------------------------
[2 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameTsWindowAccessor::sum`](sum.md),
  [`DataFrameTsWindowAccessor::mean`](mean.md),
  [`DataFrameTsWindowAccessor::max`](max.md),
  [`DataFrameTsWindowAccessor::count`](count.md): the other per-group trailing
  aggregates sharing this same window.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mean.html">
    <span class="label">Previous</span>
    <span class="title">mean</span>
  </a>
  <a class="next-link" href="sum.html">
    <span class="label">Next</span>
    <span class="title">sum</span>
  </a>
</div>


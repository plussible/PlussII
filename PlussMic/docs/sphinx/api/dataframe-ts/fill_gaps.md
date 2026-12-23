<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7dca5bf1cc03 -->

# DataFrameTsAccessor::fill_gaps

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::fill_gaps(pluss::subsp::stats::ts::GapFillMode mode = pluss::subsp::stats::ts::GapFillMode::Forward, std::optional<double> constant = std::nullopt) const
```

## What It Does

Fills missing (`NULL`) values in every bound feature according to `mode`:

- **`Forward`** (the default): each gap is filled with the nearest preceding
  non-null value (a "last observation carried forward" fill).
- **`Backward`**: each gap is filled with the nearest following non-null value.
- **`Zero`**: every gap is filled with `0.0`.
- **`Constant`**: every gap is filled with `constant` (which must be supplied, or
  the call throws).

A gap with no qualifying neighbor in the requested direction (for example, leading
nulls under `Forward`, or trailing nulls under `Backward`) remains `NULL`. This
`GapFillMode` (`pluss::subsp::stats::ts::GapFillMode`) has exactly these four
values — `Forward`, `Backward`, `Zero`, `Constant` — and no `None`/no-op member;
don't confuse it with the unrelated `TsReindexFill` used by
[`align_to()`](align_to.md), which does have a `None` value.

- `Forward`/`Backward` gaps with no qualifying neighbor in that direction (leading
  nulls under `Forward`, trailing nulls under `Backward`) remain `NULL` — neither
  mode manufactures a value from nothing.
- `Constant` requires `constant` to be supplied; calling it without one throws.
- `Zero`/`Constant` fill **every** gap unconditionally, regardless of its position,
  unlike `Forward`/`Backward`'s directional dependency.

## Parameters

**mode** (`GapFillMode`, default `Forward`)

The fill strategy, described above.

**constant** (`std::optional<double>`, default `std::nullopt`)

The fill value for `GapFillMode::Constant`. Required (and only meaningful) when
`mode == Constant`.

## Returns

`DataFrame`
    A new frame, same shape and case labels as the accessor's bound features, with
    gaps filled according to `mode`.

## Practical Examples

### Example 1

Forward-fill and backward-fill the same gapped feature.

<!-- example: table/reference/dataframe_ts/fill_gaps_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"reading_id", Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"temp",       Shelf(pluss::make_series({68.0, std::nullopt, std::nullopt, 72.0, std::nullopt}))},
  });
  std::cout << readings; std::cout << "\n";
  auto forward = readings.features({"temp"}).ts().fill_gaps();
  std::cout << forward; std::cout << "\n";
  auto backward = readings.features({"temp"}).ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Backward);
  std::cout << backward; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | reading_id  temp
-----------------------
0    | 1           68  
1    | 2           NaN 
2    | 3           NaN 
3    | 4           72  
4    | 5           NaN 
-----------------------
[5 cs x 2 feat]
===========
     | temp
-----------
0    | 68  
1    | 68  
2    | 68  
3    | 72  
4    | 72  
-----------
[5 cs x 1 feat]
===========
     | temp
-----------
0    | 68  
1    | 72  
2    | 72  
3    | 72  
4    | NULL
-----------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 2

`Zero` fills every gap unconditionally, including the trailing one `Backward` couldn't reach.

<!-- example: table/reference/dataframe_ts/fill_gaps_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading_id", Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"temp",       Shelf(pluss::make_series({68.0, std::nullopt, std::nullopt, 72.0, std::nullopt}))},
  });
  auto zero = readings.features({"temp"}).ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Zero);
  std::cout << zero; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | temp
-----------
0    | 68  
1    | 0   
2    | 0   
3    | 72  
4    | 0   
-----------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 3

`Constant` fills every gap with a caller-supplied value.

<!-- example: table/reference/dataframe_ts/fill_gaps_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading_id", Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"temp",       Shelf(pluss::make_series({68.0, std::nullopt, std::nullopt, 72.0, std::nullopt}))},
  });
  auto constant = readings.features({"temp"}).ts().fill_gaps(
      pluss::subsp::stats::ts::GapFillMode::Constant, -1.0);
  std::cout << constant; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | temp
-----------
0    |  68 
1    | -1  
2    | -1  
3    |  72 
4    | -1  
-----------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 4

`Constant` without a `constant` value throws.

<!-- example: table/reference/dataframe_ts/fill_gaps_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading_id", Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"temp",       Shelf(pluss::make_series({68.0, std::nullopt, std::nullopt, 72.0, std::nullopt}))},
  });
  try {
    auto out = readings.features({"temp"}).ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
subsp::stats::ts::fill_gaps: constant mode requires a value
```
<!-- /example -->

## See Also

- [`DataFrame::fillnull`](../dataframe/fillnull.md): a general-purpose null-filling
  method outside the `ts()` accessor, with its own value/feature-scoped shapes.
- [`DataFrameTsAccessor::insert_gaps`](insert_gaps.md): introducing missing rows for
  absent calendar periods, a different (structural) notion of "gap" than a null
  value in an existing row.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="expanding.html">
    <span class="label">Previous</span>
    <span class="title">expanding</span>
  </a>
  <a class="next-link" href="ge.html">
    <span class="label">Next</span>
    <span class="title">ge</span>
  </a>
</div>


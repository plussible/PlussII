<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2f2cb13e0e11 -->

# DataFrame::interp

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::interp(pluss::RangeView<std::string_view> features = {}, std::int64_t limit = -1) const

template <class NameRange>
DataFrame DataFrame::interp(const NameRange& features, std::int64_t limit = -1) const

DataFrame DataFrame::interp(const FillOptions& options) const
```

## What It Does

Fills numeric gaps by linear interpolation between the nearest observed value on each
side. For a null between two observed values, `interp()` computes a straight-line
value between them weighted by position — the middle of a two-cell gap gets exactly
the midpoint, a cell one-third of the way across the gap gets one third of the way
between the two neighbors, and so on.

Unlike [`ffill()`](ffill.md) and [`bfill()`](bfill.md), `interp()` only ever operates
on numeric `Series` features — passing a non-numeric feature name explicitly throws.
A leading or trailing run of nulls with no observed value on *both* sides is left
`NULL`, because there is no second endpoint to interpolate toward.

- `interp()` only interpolates numeric `Series` features. Passing a non-numeric
  feature name in `features` throws.
- A gap needs an observed value on *both* sides to be filled at all — leading and
  trailing runs of nulls are always left `NULL`, regardless of `limit`.
- For copying a neighboring observation instead of computing a linear midpoint, see
  [`ffill()`](ffill.md) and [`bfill()`](bfill.md).

## Parameters

**features** (`pluss::RangeView<std::string_view>`, optional)

Feature subset to interpolate. Leave empty (the default) to target every numeric
`Series` feature on the frame automatically. Any container of `std::string_view`-
convertible names (`std::vector<std::string>`, `std::set<std::string>`, and similar)
works too, via a generic template overload — not just a braced list or an explicit
`RangeView`.

**limit** (`std::int64_t`, default `-1`)

Maximum number of consecutive nulls to fill per gap, counted from the left edge of the
gap.

- `-1` (the default): no limit, fill every interior null that has observed values on
  both sides.
- A non-negative value: fill at most that many nulls per gap; any remaining nulls
  further into the gap stay `NULL`.

**options** (`FillOptions`)

Structured form combining `features` and `limit` in one object; equivalent to the
simple overload.

## Returns

`DataFrame`
    A new frame, same shape as the source, with interpolated values in the targeted
    numeric features. Untargeted and non-numeric features are unchanged.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Interpolate an interior gap with no limit.

<!-- example: table/reference/dataframe/interp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({
          0.0,
          10.0,
          0.0,
          0.0,
          40.0,
          0.0}), pluss::make_series(std::vector<bool>{false, true, false, false, true, false}))},
  });

  std::cout << readings; std::cout << "\n";
  auto interpolated = readings.interp();
  std::cout << interpolated; std::cout << "\n";
  return 0;
}
```

Output

```text
==============
     | reading
--------------
0    | NULL   
1    | 10     
2    | NULL   
3    | NULL   
4    | 40     
5    | NULL   
--------------
[6 cs x 1 feat]
==============
     | reading
--------------
0    | NULL   
1    | 10     
2    | 20     
3    | 30     
4    | 40     
5    | NULL   
--------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 2

Cap the fill with `limit = 1`.

<!-- example: table/reference/dataframe/interp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({
          0.0,
          10.0,
          0.0,
          0.0,
          40.0,
          0.0}), pluss::make_series(std::vector<bool>{false, true, false, false, true, false}))},
  });
  auto partially_interpolated = readings.interp({}, 1);
  std::cout << partially_interpolated; std::cout << "\n";
  return 0;
}
```

Output

```text
==============
     | reading
--------------
0    | NULL   
1    | 10     
2    | 20     
3    | NULL   
4    | 40     
5    | NULL   
--------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/interp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.interp({"nope"});
    std::cout << "interp: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::interp: unknown feature 'nope'
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/interp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({
          0.0,
          10.0,
          0.0,
          0.0,
          40.0,
          0.0}), pluss::make_series(std::vector<bool>{false, true, false, false, true, false}))},
  });
  DataFrame bad;
  try {
    auto partially_interpolated = bad.interp({}, 1);
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ffill`](ffill.md) / [`DataFrame::bfill`](bfill.md): propagate an
  existing observation instead of interpolating a new value.
- [`DataFrame::fillnull`](fillnull.md): write an explicit constant replacement value.
- [`DataFrame::dropnull`](dropnull.md): remove missing rows entirely instead of filling
  them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="insert.html">
    <span class="label">Previous</span>
    <span class="title">insert</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>


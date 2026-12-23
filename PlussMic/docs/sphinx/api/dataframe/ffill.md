<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1513f55ed159 -->

# DataFrame::ffill

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::ffill(std::int64_t limit = -1) const

DataFrame DataFrame::ffill(const FillOptions& options) const
```

## What It Does

Forward-fills missing values: each null cell is replaced by the last *observed* value
above it in the same feature, propagating downward. `ffill()` works on every `Shelf`
kind PlussMic supports — `Series`, `Note`, `Timeline`, and `TimeIndex` — not just
numeric features.

A leading run of nulls with no earlier observed value in the same feature is left
`NULL` — there is nothing above it to carry forward.

- `ffill()` propagates downward feature by feature; values never cross feature
  boundaries.
- Unlike [`interp()`](interp.md), `ffill()` is not restricted to numeric `Series`
  features — it works on `Note`, `Timeline`, and `TimeIndex` columns too.
- A leading run of nulls with no earlier observed value in that feature stays `NULL`,
  no matter the `limit`.
- For the opposite direction (propagating the next observed value backward), see
  [`bfill()`](bfill.md). For numeric linear interpolation between two observed
  neighbors, see [`interp()`](interp.md).

## Parameters

**limit** (`std::int64_t`, default `-1`)

Maximum number of consecutive nulls to fill per run, counted starting from the null
closest to the last observed value and moving away from it.

- `-1` (the default): no limit, fill every null that has an earlier observed value.
- A non-negative value: fill at most that many nulls per run; any remaining nulls
  further from the anchor stay `NULL`.

**options** (`FillOptions`)

Structured form for targeting a feature subset:

- `features`: the feature names to fill. Empty (the default) targets every feature on
  the frame.
- `limit`: same meaning as the simple overload's `limit`.

## Returns

`DataFrame`
    A new frame, same shape as the source, with nulls forward-filled in the targeted
    features. Untargeted features are unchanged.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Forward-fill a numeric feature with no run-length limit.

<!-- example: table/reference/dataframe/ffill_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sensor = DataFrame({
      {"sales", Shelf(pluss::make_series({
          0.0,
          0.0,
          10.0,
          0.0,
          0.0,
          0.0,
          20.0}), pluss::make_series(std::vector<bool>{false, false, true, false, false, false, true}))},
  });

  std::cout << sensor; std::cout << "\n";
  auto filled = sensor.ffill();
  std::cout << filled; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
0    | NULL 
1    | NULL 
2    | 10   
3    | NULL 
4    | NULL 
5    | NULL 
6    | 20   
------------
[7 cs x 1 feat]
============
     | sales
------------
0    | NULL 
1    | NULL 
2    | 10   
3    | 10   
4    | 10   
5    | 10   
6    | 20   
------------
[7 cs x 1 feat]
```
<!-- /example -->

### Example 2

Cap the run length with `limit = 2`.

<!-- example: table/reference/dataframe/ffill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sensor = DataFrame({
      {"sales", Shelf(pluss::make_series({
          0.0,
          0.0,
          10.0,
          0.0,
          0.0,
          0.0,
          20.0}), pluss::make_series(std::vector<bool>{false, false, true, false, false, false, true}))},
  });
  auto partially_filled = sensor.ffill(2);
  std::cout << partially_filled; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
0    | NULL 
1    | NULL 
2    | 10   
3    | 10   
4    | 10   
5    | NULL 
6    | 20   
------------
[7 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: an argument outside its allowed range.

<!-- example: table/reference/dataframe/ffill_3.cpp -->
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
    auto r = df.ffill(-5);
    std::cout << "ffill: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::ffill: limit must be -1 or >= 0
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/ffill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sensor = DataFrame({
      {"sales", Shelf(pluss::make_series({
          0.0,
          0.0,
          10.0,
          0.0,
          0.0,
          0.0,
          20.0}), pluss::make_series(std::vector<bool>{false, false, true, false, false, false, true}))},
  });
  DataFrame bad;
  try {
    auto partially_filled = bad.ffill(2);
  } catch (const pluss::Error& e) {
    std::cout << "ffill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ffill: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::bfill`](bfill.md): propagate the next observed value backward instead
  of the previous one forward.
- [`DataFrame::interp`](interp.md): fill numeric gaps by interpolating between
  neighbors instead of copying one of them.
- [`DataFrame::fillnull`](fillnull.md): write an explicit replacement value instead of
  borrowing a neighboring observation.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="features.html">
    <span class="label">Previous</span>
    <span class="title">features</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>


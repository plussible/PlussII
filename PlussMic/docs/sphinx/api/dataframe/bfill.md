<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6bd3cd38e266 -->

# DataFrame::bfill

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::bfill(std::int64_t limit = -1) const

DataFrame DataFrame::bfill(const FillOptions& options) const
```

## What It Does

Backward-fills missing values: each null cell is replaced by the next *observed* value
below it in the same feature, propagating upward. `bfill()` works on every `Shelf`
kind PlussMic supports — `Series`, `Note`, `Timeline`, and `TimeIndex` — not just
numeric features, since propagating an existing observation doesn't require numeric
semantics the way interpolation does.

A trailing run of nulls with no later observed value in the same feature is left
`NULL` — there is nothing below it to borrow from.

- `bfill()` propagates upward feature by feature; values never cross feature
  boundaries.
- Unlike [`interp()`](interp.md), `bfill()` is not restricted to numeric `Series`
  features — it works on `Note`, `Timeline`, and `TimeIndex` columns too.
- A trailing run of nulls with no later observed value in that feature stays `NULL`,
  no matter the `limit`.
- For the opposite direction (propagating the last observed value forward), see
  [`ffill()`](ffill.md). For numeric linear interpolation between two observed
  neighbors, see [`interp()`](interp.md).

## Parameters

**limit** (`std::int64_t`, default `-1`)

Maximum number of consecutive nulls to fill per run, counted starting from the null
closest to the next observed value and moving away from it.

- `-1` (the default): no limit, fill every null that has a later observed value.
- A non-negative value: fill at most that many nulls per run; any remaining nulls
  further from the anchor stay `NULL`.

**options** (`FillOptions`)

Structured form for targeting a feature subset:

- `features`: the feature names to fill. Empty (the default) targets every feature on
  the frame.
- `limit`: same meaning as the simple overload's `limit`.

## Returns

`DataFrame`
    A new frame, same shape as the source, with nulls backward-filled in the targeted
    features. Untargeted features are unchanged.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Backward-fill a `Note` feature with no run-length limit.

<!-- example: table/reference/dataframe/bfill_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto city_valid = pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool);
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "", "Tema", "", "Kumasi"}), city_valid)},
  });

  std::cout << orders; std::cout << "\n";
  auto filled = orders.bfill();
  std::cout << filled; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | city  
-------------
0    | Accra 
1    | NULL  
2    | NULL  
3    | Tema  
4    | NULL  
5    | Kumasi
-------------
[6 cs x 1 feat]
=============
     | city  
-------------
0    | Accra 
1    | Tema  
2    | Tema  
3    | Tema  
4    | Kumasi
5    | Kumasi
-------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 2

Cap the run length with `limit = 1`.

<!-- example: table/reference/dataframe/bfill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool);
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "", "Tema", "", "Kumasi"}), city_valid)},
  });
  auto partially_filled = orders.bfill(1);
  std::cout << partially_filled; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | city  
-------------
0    | Accra 
1    | NULL  
2    | Tema  
3    | Tema  
4    | Kumasi
5    | Kumasi
-------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: an argument outside its allowed range.

<!-- example: table/reference/dataframe/bfill_3.cpp -->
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
    auto r = df.bfill(-5);
    std::cout << "bfill: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::bfill: limit must be -1 or >= 0
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/bfill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool);
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "", "Tema", "", "Kumasi"}), city_valid)},
  });
  DataFrame bad;
  try {
    auto partially_filled = bad.bfill(1);
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bfill: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ffill`](ffill.md): propagate the previous observed value forward
  instead of the next one backward.
- [`DataFrame::interp`](interp.md): fill numeric gaps by interpolating between
  neighbors instead of copying one of them.
- [`DataFrame::fillnull`](fillnull.md): write an explicit replacement value instead of
  borrowing a neighboring observation.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="astype.html">
    <span class="label">Previous</span>
    <span class="title">astype</span>
  </a>
  <a class="next-link" href="bottom.html">
    <span class="label">Next</span>
    <span class="title">bottom</span>
  </a>
</div>


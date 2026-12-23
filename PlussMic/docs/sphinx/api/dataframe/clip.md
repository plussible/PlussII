<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6e8e7ea49d38 -->

# DataFrame::clip

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::clip(double min_value, double max_value) const
```

## What It Does

Clamps every numeric feature on the frame to the closed range `[min_value, max_value]`:
a value below `min_value` becomes `min_value`, a value above `max_value` becomes
`max_value`, and everything already inside the range is left untouched. This is a
whole-frame elementwise operation — there is no per-feature bounds parameter, so `clip()`
applies one shared range across every numeric column on the frame in a single call.

The common use is capping outliers before a summary or a model input — a small number of
extreme values (a data-entry typo, a sensor spike) can otherwise dominate a `mean()` or a
`std()` far out of proportion to how much they should matter.

- `clip()` applies one shared `[min_value, max_value]` range to **every** numeric
  feature on the frame. If different features genuinely need different bounds, clip them
  one at a time via [`assign()`](assign.md) with a per-feature expression instead of a
  single `clip()` call.
- Nulls pass through unchanged — `clip()` is not a substitute for
  [`fillnull()`](fillnull.md).
- `min_value` should not exceed `max_value`; passing a backwards range collapses every
  numeric cell to a single value, which is rarely the intent.

## Parameters

**min_value** (`double`)

Lower bound. Any numeric cell below this value is replaced with `min_value`.

**max_value** (`double`)

Upper bound. Any numeric cell above this value is replaced with `max_value`.

## Returns

`DataFrame`
    A new frame with every numeric feature clamped into `[min_value, max_value]`.
    Non-numeric features (`Note`, `Timeline`, `TimeIndex`) and null cells are left
    exactly as they were.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Cap an outlier-prone price column at 500 before summarizing it.

<!-- example: table/reference/dataframe/clip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  std::cout << orders; std::cout << "\n";
  auto capped = orders.clip(0.0, 500.0);
  std::cout << capped; std::cout << "\n";
  return 0;
}
```

Output

```text
====================================================
     | order_id  city    units  unit_price  discount
----------------------------------------------------
0    | 101       Accra   2      1200        0.1     
1    | 102       Accra   5      45.5        0.05    
2    | 103       Tema    1      1150        NULL    
3    | 104       Tema    3      320         0.08    
4    | 105       Kumasi  4      42          0.05    
5    | 106       Kumasi  2      NULL        0.12    
----------------------------------------------------
[6 cs x 5 feat]
====================================================
     | order_id  city    units  unit_price  discount
----------------------------------------------------
0    | 101       Accra   2      500         0.1     
1    | 102       Accra   5      45.5        0.05    
2    | 103       Tema    1      500         NULL    
3    | 104       Tema    3      320         0.08    
4    | 105       Kumasi  4      42          0.05    
5    | 106       Kumasi  2      NULL        0.12    
----------------------------------------------------
[6 cs x 5 feat]
```
<!-- /example -->

### Example 2

Clip to a narrow range: values below the lower bound rise to it and values above the upper bound fall to it.

<!-- example: table/reference/dataframe/clip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({-1.5, 2.0, -3.0}))},
      {"b", Shelf(pluss::make_series({0.0, -4.0, 6.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.clip(-1.0, 1.0) << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | -1.5   0  
1    |  2    -4  
2    | -3     6  
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | -1     0  
1    |  1    -1  
2    | -1     1  
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/clip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({-1.5, 2.0, -3.0}))},
      {"b", Shelf(pluss::make_series({0.0, -4.0, 6.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.clip(-1.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clip: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::round`](round.md): a different elementwise numeric cleanup, rounding
  instead of clamping.
- [`DataFrame::fillnull`](fillnull.md): handle missing values, which `clip()`
  deliberately leaves alone.
- [`DataFrame::replace`](replace.md): swap specific values rather than clamping a whole
  range.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="combine.html">
    <span class="label">Next</span>
    <span class="title">combine</span>
  </a>
</div>


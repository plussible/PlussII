<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f75f7843888f -->

# DataFrame::mask

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::mask(const Shelf& bool_mask, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::mask(const Shelf& bool_mask, const AlignOptions& options, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::mask(const Shelf& bool_mask, pluss::RangeView<std::string_view> features, const AlignOptions& options) const
```

## What It Does

Replaces every cell with `NULL` wherever `bool_mask` is `true`, leaving every other
cell untouched. This is the inverse of [`filter()`](filter.md): `filter()` keeps or
drops entire **rows** based on a mask, while `mask()` blanks out individual **cells**
across the selected features without removing any row, and every feature keeps its
original shape and case count.

- `mask()` never changes the frame's shape or case count — it only ever replaces
  values with `NULL`, the same way [`isnull()`](isnull.md) never removes rows either.
- A mask entry that is itself missing behaves like `false`: the corresponding row is
  left alone, not nulled "just in case."
- `mask()` is non-mutating; it always returns a new frame.

## Parameters

**bool_mask** (`const Shelf&`)

A boolean mask with one entry per case. `true` nulls the corresponding row's selected
cells; `false` (or a missing mask entry, treated the same as `false`) leaves it alone.

**features** (`pluss::RangeView<std::string_view>`, default `{}`)

Which features `bool_mask` is applied to. Leave empty (the default) to null out the
masked rows across **every** feature on the frame; pass a subset to restrict the
effect to just those columns.

**options** (`const AlignOptions&`, optional)

Controls how `bool_mask` is aligned to the frame's case axis when it doesn't already
match exactly — the same alignment mechanism used throughout the arithmetic and
comparison families (see [`add()`](add.md)).

## Returns

`DataFrame`
    A new frame, same shape as the source, with `NULL` written into every selected
    feature wherever `bool_mask` was `true`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Null out every feature on rows where a threshold is crossed.

<!-- example: table/reference/dataframe/mask_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"score", Shelf(pluss::make_series({45.0, 88.0, 30.0}))},
      {"bonus", Shelf(pluss::make_series({5.0, 10.0, 2.0}))},
  });
  std::cout << orders; std::cout << "\n";
  auto low = orders.features("score") < 50.0;
  auto masked = orders.mask(low);
  std::cout << masked; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | score  bonus
-------------------
0    | 45     5    
1    | 88     10   
2    | 30     2    
-------------------
[3 cs x 2 feat]
===================
     | score  bonus
-------------------
0    | NULL   NULL 
1    | 88     10   
2    | NULL   NULL 
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Restrict the effect to just one feature.

<!-- example: table/reference/dataframe/mask_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"score", Shelf(pluss::make_series({45.0, 88.0, 30.0}))},
      {"bonus", Shelf(pluss::make_series({5.0, 10.0, 2.0}))},
  });
  auto low = orders.features("score") < 50.0;
  auto scoped = orders.mask(low, {"score"});
  std::cout << scoped; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | score  bonus
-------------------
0    | NULL   5    
1    | 88     10   
2    | NULL   2    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/mask_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"score", Shelf(pluss::make_series({45.0, 88.0, 30.0}))},
      {"bonus", Shelf(pluss::make_series({5.0, 10.0, 2.0}))},
  });
  auto low = orders.features("score") < 50.0;
  DataFrame bad;
  try {
    auto scoped = bad.mask(low, {"score"});
  } catch (const pluss::Error& e) {
    std::cout << "mask: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mask: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::filter`](filter.md): the row-dropping counterpart — removes rows
  entirely instead of nulling cells in place.
- [`DataFrame::put`](put.md): write a specific replacement value where a condition
  holds, rather than always writing `NULL`.
- [`DataFrame::fillnull`](fillnull.md): the inverse direction — replace `NULL` cells
  with a value instead of creating them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="match.html">
    <span class="label">Next</span>
    <span class="title">match</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f8dc0a1d5c1a -->

# DataFrame::place

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::place(std::string name,
                           const Shelf& feature,
                           std::string_view anchor_feature,
                           bool after = false) const
DataFrame DataFrame::place(std::string_view name,
                           std::string_view anchor_feature,
                           bool after = false) const
```

## What It Does

Positions one feature relative to another named anchor feature, either inserting a
brand-new column there or moving an existing one — without having to restate the
frame's entire column order the way [`reorder()`](reorder.md)'s explicit-list
overload would. The first overload's `name` may or may not already exist on the
frame: if it doesn't, `place()` inserts `feature` as a new column next to `anchor`;
if it does, the existing column is replaced in place with `feature`'s values and,
if it wasn't already adjacent to `anchor`, moved there. The second overload always
moves an existing feature (by name only, keeping its current values) relative to
`anchor_feature`.

- With the first overload, if `name` already exists on the frame, `feature` replaces
  its current values in addition to relocating it — this overload can both rewrite
  and reposition a column in one call.
- `anchor_feature` must always already exist on the frame; an unknown anchor throws.
- Unlike [`reorder()`](reorder.md), `place()` only ever positions one feature at a
  time, relative to exactly one anchor — reach for `reorder()` when several features
  need to move in the same call.

## Parameters

**name** (`std::string` or `std::string_view`)

The feature to insert or move. For the first overload, a name not already on the
frame inserts `feature` as new; a name that already exists replaces that column's
values with `feature` and relocates it next to `anchor_feature`.

**feature** (`const Shelf&`, first overload only)

The column data to write at the target position. Its length must match the frame's
case count (when the frame already has features).

**anchor_feature** (`std::string_view`)

The existing feature `name` is placed immediately before or after. Must already
exist on the frame.

**after** (`bool`, default `false`)

`false` places `name` immediately **before** `anchor_feature`; `true` places it
immediately **after**.

## Returns

`DataFrame`
    A new frame with `name` inserted or relocated next to `anchor_feature`; every
    other feature keeps its relative order.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Insert a brand-new feature right after an existing one.

<!-- example: table/reference/dataframe/place_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto profit = Shelf(pluss::make_series({40.0, 35.0, 30.0}));
  auto with_profit = orders.place("profit", profit, "sales", /*after=*/true);
  std::cout << with_profit; std::cout << "\n";
  return 0;
}
```

Output

```text
==================================
     | id    sales  profit  city  
----------------------------------
0    | 1     100    40      Accra 
1    | 2     120    35      Tema  
2    | 3     90     30      Kumasi
----------------------------------
[3 cs x 4 feat]
```
<!-- /example -->

### Example 2

Move an existing feature next to a different anchor.

<!-- example: table/reference/dataframe/place_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto city_first = orders.place("city", "id", /*after=*/false);
  std::cout << city_first; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | city    id    sales
--------------------------
0    | Accra   1     100  
1    | Tema    2     120  
2    | Kumasi  3     90   
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/place_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto city_first = bad.place("city", "id", /*after=*/false);
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
place: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::reorder`](reorder.md): move several features at once, including
  before/after-anchor placement via `ReorderSpec`.
- [`DataFrame::insert`](insert.md): insert a new feature by positional index rather
  than by anchor name.
- [`DataFrame::drop`](drop.md): remove a feature entirely, the complement of
  inserting one with `place()`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pivot_table.html">
    <span class="label">Previous</span>
    <span class="title">pivot_table</span>
  </a>
  <a class="next-link" href="plot.html">
    <span class="label">Next</span>
    <span class="title">plot</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3e1b392a43a7 -->

# DataFrame::isnull

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::isnull(pluss::RangeView<std::string_view> features = {}) const

template <class NameRange>
DataFrame DataFrame::isnull(const NameRange& features) const
```

## What It Does

Returns a same-shape frame of booleans marking exactly which cells are missing: `true`
where the source cell is null, `false` where a value was observed. This is the
elementwise inspection primitive behind most of the missing-data workflow —
[`fillnull()`](fillnull.md), [`dropnull()`](dropnull.md), and `describe()`'s null-skipping
all answer questions that `isnull()` lets you answer explicitly and visually first.

Leave `features` empty (the default) to check every feature on the frame; pass an
explicit subset when only certain columns matter for a downstream decision (a join key,
say, where nulls elsewhere on the frame are expected and irrelevant).

- `isnull` finds missing cells only. A `NaN` or an infinity is a **value**, so it is not flagged here: ask [`isnan`](isnan.md) or [`isinf`](isinf.md) for those, and [`invalid`](invalid.md) for all three at once. See [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- `isnull()` never mutates the frame or changes which cells are null; it is a pure
  read-only inspection.
- Combine the result with [`any(Axis::Case)`](any.md) to collapse the per-cell mask down
  to one boolean per row (`orders.isnull().any(pluss::table::Axis::Case)`), which is
  exactly how [`info()`](info.md) computes its `Null Case Rows` count.
- `isnull()` and [`notnull()`](notnull.md) are exact complements of each other,
  cell-for-cell.

## Parameters

**features** (`pluss::RangeView<std::string_view>`, default empty)

Feature names to check for missingness. Leave empty to check every feature on the frame;
pass a subset to restrict the resulting mask to just those columns. Any container of
`std::string_view`-convertible names (`std::vector<std::string>`, `std::set<std::string>`,
and similar) works too, via a generic template overload — not just a braced list or an
explicit `RangeView`.

## Returns

`DataFrame`
    A frame with the same case axis as the source and one boolean feature per checked
    column, `true` wherever that cell was null in the source.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check every feature on a frame with two independently missing cells.

<!-- example: table/reference/dataframe/isnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  auto mask = orders.isnull();
  std::cout << mask; std::cout << "\n";
  return 0;
}
```

Output

```text
============================================================
     | order_id  city   product  units  unit_price  discount
------------------------------------------------------------
0    | false     false  false    false  false       false   
1    | false     false  false    false  false       false   
2    | false     false  false    false  false       true    
3    | false     false  false    false  false       false   
4    | false     false  false    false  false       false   
5    | false     false  false    false  true        false   
------------------------------------------------------------
[6 cs x 6 feat]
```
<!-- /example -->

### Example 2

Restrict the check to one feature you specifically care about.

<!-- example: table/reference/dataframe/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto price_mask = orders.isnull({"unit_price"});
  std::cout << price_mask << "\n";
  return 0;
}
```

Output

```text
=================
     | unit_price
-----------------
0    | false     
1    | false     
2    | false     
3    | false     
4    | false     
5    | true      
-----------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/isnull_3.cpp -->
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
    auto r = df.isnull({"nope"});
    std::cout << "isnull: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::isnull: unknown feature 'nope'
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/isnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  DataFrame bad;
  try {
    auto price_mask = bad.isnull({"unit_price"});
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::notnull`](notnull.md): the inverted mask (`true` where observed).
- [`DataFrame::fillnull`](fillnull.md): replace nulls with a value instead of just
  locating them.
- [`DataFrame::dropnull`](dropnull.md): drop rows based on a missingness rule instead of
  inspecting cell-by-cell.
- [`DataFrame::filter`](filter.md): a natural next step once you have a mask you want to
  filter rows with.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isneginf.html">
    <span class="label">Previous</span>
    <span class="title">isneginf</span>
  </a>
  <a class="next-link" href="isposinf.html">
    <span class="label">Next</span>
    <span class="title">isposinf</span>
  </a>
</div>


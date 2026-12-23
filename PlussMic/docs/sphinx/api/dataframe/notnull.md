<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4e71b03b0d08 -->

# DataFrame::notnull

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::notnull(pluss::RangeView<std::string_view> features = {}) const

template <class NameRange>
DataFrame DataFrame::notnull(const NameRange& features) const
```

## What It Does

Returns a same-shape frame of booleans marking exactly which cells were **observed**:
`true` where the source cell has a value, `false` where it is null — the exact
complement of [`isnull()`](isnull.md), cell for cell. It exists as its own named method
rather than forcing every caller to write `!isnull()`-style negation, because "which
cells are usable" reads more directly than "which cells are not missing" at most call
sites (building a mask to `filter()` on, for instance).

- `notnull` is `true` for every cell that is not missing, including a `NaN` or an infinity (they are values). Use [`notnan`](notnan.md) / [`notinf`](notinf.md) to ask about those, and see [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- `notnull()` and `isnull()` are exact complements: for any cell,
  `notnull()` reports `true` exactly where `isnull()` reports `false`.
- Some codebases spell this `notna()`; in PlussMic, `notnull()` is the name, and it does
  not have a separate `notna()` alias — use `notnull()` consistently.
- Like `isnull()`, this is a pure inspection method; it never mutates the frame or
  changes any values.

## Parameters

**features** (`pluss::RangeView<std::string_view>`, default empty)

Feature names to check. Leave empty to check every feature on the frame; pass a subset
to restrict the resulting mask to just those columns. Any container of
`std::string_view`-convertible names (`std::vector<std::string>`, `std::set<std::string>`,
and similar) works too, via a generic template overload — not just a braced list or an
explicit `RangeView`.

## Returns

`DataFrame`
    A frame with the same case axis as the source and one boolean feature per checked
    column, `true` wherever that cell held an observed (non-null) value in the source.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Build a mask of which `unit_price` values are usable.

<!-- example: table/reference/dataframe/notnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
  });

  auto price_observed = orders.notnull({"unit_price"});
  std::cout << price_observed; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | unit_price
-----------------
0    | true      
1    | true      
2    | true      
3    | true      
4    | true      
5    | false     
-----------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 2

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/notnull_2.cpp -->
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
    auto r = df.notnull({"nope"});
    std::cout << "notnull: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::notnull: unknown feature 'nope'
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/notnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto price_observed = bad.notnull({"unit_price"});
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnull: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::isnull`](isnull.md): the inverted mask (`true` where missing).
- [`DataFrame::dropnull`](dropnull.md): drop rows based on a missingness rule directly,
  without building the mask yourself first.
- [`DataFrame::filter`](filter.md): use a `notnull()`/`isnull()` mask to select rows.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnan.html">
    <span class="label">Previous</span>
    <span class="title">notnan</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>


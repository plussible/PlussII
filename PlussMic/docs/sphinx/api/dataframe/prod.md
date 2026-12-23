<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0d0124ac5959 -->

# DataFrame::prod

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::prod(Axis axis = Axis::Case, bool skipnull = true) const
```

## What It Does

Reduces every numeric feature to the product of its values, returning one `Shelf`
whose entries line up with the frame's numeric feature names — the same shape
[`sum()`](sum.md) returns, but multiplying instead of adding. Non-numeric features are
skipped entirely, the same rule every other single-statistic reducer in this family
follows.

- `prod()`'s result is labeled by feature name (`Axis::Case`) or by case index
  (`Axis::Feature`), and prints like a small labeled `Series`, not like a row sliced
  from the source frame.
- Non-numeric features never appear in the result; they are neither multiplied as an
  error nor silently coerced.
- A product that would overflow or underflow `double` precision follows ordinary IEEE
  754 behavior (`inf` / `0.0`), the same as any other floating-point multiplication in
  the library.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) multiplies down each feature's cases,
producing one product per feature. `Axis::Feature` multiplies across each row's
features instead, producing one product per case — for example, multiplying a `units`
column by a `unit_price` column row-by-row to get each row's line total.

**skipnull** (`bool`, default `true`)

Controls how a missing value affects that reduction's result:

- `true` (the default): missing values are excluded from the product entirely, as if
  they were never part of the multiplication.
- `false`: a single missing value poisons the entire reduction it participates in,
  which comes back `NULL`.

## Returns

`Shelf`
    One entry per participating numeric feature (`Axis::Case`) or per case
    (`Axis::Feature`), holding the product of that reduction's values.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Multiply every numeric feature's values, skipping missing values (the default).

<!-- example: table/reference/dataframe/prod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  auto products = orders.prod();
  std::cout << products; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  1.228251417e+12
     units  240
unit_price  8.438976e+11
  discount  2.4e-06
ptype: Series
```
<!-- /example -->

### Example 2

Disable null-skipping to see a missing value propagate.

<!-- example: table/reference/dataframe/prod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto products_strict = orders.prod(Axis::Case, false);
  std::cout << products_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  1.228251417e+12
     units  240
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Use `Axis::Feature` to multiply across a row's features instead of down a feature's cases — here, computing each order's line total as `units * unit_price`.

<!-- example: table/reference/dataframe/prod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto line_totals = orders.features({"units", "unit_price"}).prod(Axis::Feature);
  std::cout << line_totals; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2400
1  227.5
2  1150
3  960
4  168
5  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/prod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  DataFrame bad;
  try {
    auto products_strict = bad.prod(Axis::Case, false);
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prod: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::sum`](sum.md): the additive counterpart, sharing the same `axis` /
  `skipnull` shape.
- [`DataFrame::cumprod`](cumprod.md): the running product at every position, instead of
  one final product per feature.
- [`DataFrame::mean`](mean.md), [`DataFrame::std`](std.md): the other single-statistic
  reductions in this family.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pow.html">
    <span class="label">Previous</span>
    <span class="title">pow</span>
  </a>
  <a class="next-link" href="ptypes.html">
    <span class="label">Next</span>
    <span class="title">ptypes</span>
  </a>
</div>


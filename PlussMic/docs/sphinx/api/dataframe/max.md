<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d8811619d0e3 -->

# DataFrame::max

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::max(Axis axis = Axis::Case, bool skipnull = true) const
```

## What It Does

Reduces every numeric feature to its largest observed value, returning one `Shelf`
whose entries line up with the frame's numeric feature names — the same shape
[`min()`](min.md), [`sum()`](sum.md), and [`mean()`](mean.md) return. Non-numeric
features are skipped entirely rather than compared as an error.

- `max()`'s result is labeled by feature name and prints like a small labeled `Series`,
  not like a row sliced from the source frame.
- Non-numeric features never appear in the result; text and time features are not
  compared as an error, they are simply absent from the returned `Shelf`.
- `max()` reports the largest *value*, not the case it came from — pair it with
  [`arrange()`](arrange.md) or a boolean mask built from
  [`filter()`](filter.md) if you also need the row that produced it.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) reduces down each feature's cases,
producing one maximum per feature. `Axis::Feature` reduces across each row's features
instead, producing one value per case.

**skipnull** (`bool`, default `true`)

Controls how a missing value affects that feature's result:

- `true` (the default): missing values are excluded from the comparison entirely, so the
  maximum is whatever was actually observed.
- `false`: a single missing value in a feature poisons that feature's result, which comes
  back `NULL`.

## Returns

`Shelf`
    One entry per participating numeric feature, labeled by feature name, holding that
    feature's largest observed value.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Find the maximum of every numeric feature, skipping missing values (the default).

<!-- example: table/reference/dataframe/max_1.cpp -->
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

  auto largest = orders.max();
  std::cout << largest; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  106
     units  5
unit_price  1200
  discount  0.12
ptype: Series
```
<!-- /example -->

### Example 2

Disable null-skipping to see a missing value propagate.

<!-- example: table/reference/dataframe/max_2.cpp -->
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
  auto largest_strict = orders.max(Axis::Case, false);
  std::cout << largest_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  106
     units  5
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/max_3.cpp -->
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
    auto largest_strict = bad.max(Axis::Case, false);
  } catch (const pluss::Error& e) {
    std::cout << "max: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
max: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::min`](min.md): the corresponding smallest observed value, sharing the same
  `axis` / `skipnull` shape.
- [`DataFrame::describe`](describe.md): reports both `min` and `max` alongside several
  other statistics in one call.
- [`DataFrame::clip`](clip.md): bound every numeric feature's values into a range, rather
  than reporting the range's current extremes.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="matrix.html">
    <span class="label">Previous</span>
    <span class="title">matrix</span>
  </a>
  <a class="next-link" href="mean.html">
    <span class="label">Next</span>
    <span class="title">mean</span>
  </a>
</div>


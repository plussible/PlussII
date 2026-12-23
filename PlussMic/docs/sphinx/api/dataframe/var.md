<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dcb0dc9c0c42 -->

# DataFrame::var

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::var(Axis axis = Axis::Case, bool skipnull = true) const
Shelf DataFrame::var(Axis axis, const StatisticOptions& options) const
```

## What It Does

Reduces every numeric feature to its variance, returning one `Shelf` whose entries line
up with the frame's numeric feature names — the same shape [`std()`](std.md) returns,
without the final square root. Non-numeric features are skipped entirely rather than
coerced into a statistic that wouldn't mean anything.

By default this is the **sample** variance: the sum of squared deviations from the mean
is divided by `n - 1` rather than `n`. The `StatisticOptions` overload exposes the same
two fields as `std()`'s structured overload — `ddof` to switch to the population
variance, and `min_count` to require a minimum number of observations before a feature's
result counts as valid.

- `var()`'s result is labeled by feature name and prints like a small labeled `Series`,
  not like a row sliced from the source frame.
- Non-numeric features never appear in the result; they are neither computed as an error
  nor silently coerced.
- A feature with one observed value has no sample variance: 0 divided by (1 - 1) is
  `NaN`. With `ddof = 0` it is 0. A feature with no observed value, or fewer than
  `min_count`, reports `NULL`.
- `var()` and `std()` always agree up to a square root: `std()`'s result is `var()`'s
  result with `std::sqrt` applied element-wise, under matching `ddof`.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) reduces down each feature's cases,
producing one variance per feature. `Axis::Feature` reduces across each row's features
instead, producing one value per case.

**skipnull** (`bool`, default `true`)

Controls how a missing value affects that feature's result:

- `true` (the default): missing values are excluded from the computation entirely, so
  the variance reflects only the observed values.
- `false`: a single missing value in a feature poisons that feature's result, which comes
  back `NULL`.

**options** (`const StatisticOptions&`)

A structured policy for the same reduction:

- `ddof` (`std::int64_t`, default `1`): the delta-degrees-of-freedom subtracted from `n`
  in the divisor. `ddof = 1` (the default under either overload) is the sample variance;
  `ddof = 0` is the population variance, dividing by the full observed count instead of
  `n - 1`.
- `min_count` (`std::int64_t`, default `1`): the minimum number of non-null observations
  a feature must have before it is assigned a real result at all; a feature with fewer
  observed values than `min_count` reports `NULL` regardless of `ddof`.

## Returns

`Shelf`
    One entry per participating numeric feature, labeled by feature name, holding that
    feature's variance.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the sample variance, skipping missing values (the default).

<!-- example: table/reference/dataframe/var_1.cpp -->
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

  auto spread = orders.var();
  std::cout << spread; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  3.5
     units  2.166666667
unit_price  336993.25
  discount  0.00095
ptype: Series
```
<!-- /example -->

### Example 2

Disable null-skipping to see a missing value propagate.

<!-- example: table/reference/dataframe/var_2.cpp -->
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
  auto spread_strict = orders.var(Axis::Case, false);
  std::cout << spread_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  3.5
     units  2.166666667
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Use the `StatisticOptions` overload to compute the population variance instead of the sample variance.

<!-- example: table/reference/dataframe/var_3.cpp -->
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
  StatisticOptions population;
  population.ddof = 0;

  auto spread_population = orders.var(Axis::Case, population);
  std::cout << spread_population; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  2.916666667
     units  1.805555556
unit_price  269594.6
  discount  0.00076
ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/var_4.cpp -->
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
    auto spread_strict = bad.var(Axis::Case, false);
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
var: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::std`](std.md): the square root of this statistic, in the same units as the
  original data rather than squared units.
- [`DataFrame::mean`](mean.md): the center each squared deviation in this computation is
  measured from.
- [`DataFrame::describe`](describe.md): reports `std` (not `var` directly) alongside
  several other statistics in one call.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="update.html">
    <span class="label">Previous</span>
    <span class="title">update</span>
  </a>
  <a class="next-link" href="view.html">
    <span class="label">Next</span>
    <span class="title">view</span>
  </a>
</div>


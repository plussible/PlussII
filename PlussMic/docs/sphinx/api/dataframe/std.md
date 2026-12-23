<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6a2a3e5952ee -->

# DataFrame::std

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::std(Axis axis = Axis::Case, bool skipnull = true) const
Shelf DataFrame::std(Axis axis, const StatisticOptions& options) const
```

## What It Does

Reduces every numeric feature to its standard deviation, returning one `Shelf` whose
entries line up with the frame's numeric feature names — the same shape
[`sum()`](sum.md) and [`mean()`](mean.md) return. Non-numeric features are skipped
entirely rather than coerced into a statistic that wouldn't mean anything.

By default this is the **sample** standard deviation: the sum of squared deviations from
the mean is divided by `n - 1` rather than `n`, the conventional correction for
estimating a population's spread from a finite sample. The `StatisticOptions` overload
lets you override that divisor explicitly via `ddof` when you need the **population**
standard deviation instead (divide by `n`), or require a minimum number of observations
before a feature's result counts as valid.

- `std()`'s result is labeled by feature name and prints like a small labeled `Series`,
  not like a row sliced from the source frame.
- Non-numeric features never appear in the result; they are neither computed as an error
  nor silently coerced.
- A feature with one observed value has no sample standard deviation: 0 divided by (1 - 1) is
  `NaN`. With `ddof = 0` it is 0. A feature with no observed value, or fewer than
  `min_count`, reports `NULL`.
- For the corresponding variance (the squared statistic, no square root applied), see
  [`var()`](var.md), which shares the exact same `axis` / `skipnull` / `StatisticOptions`
  shape.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) reduces down each feature's cases,
producing one standard deviation per feature. `Axis::Feature` reduces across each row's
features instead, producing one value per case.

**skipnull** (`bool`, default `true`)

Controls how a missing value affects that feature's result:

- `true` (the default): missing values are excluded from the computation entirely, so
  the standard deviation reflects only the observed values.
- `false`: a single missing value in a feature poisons that feature's result, which comes
  back `NULL`.

**options** (`const StatisticOptions&`)

A structured policy for the same reduction, exposing two fields the short overload
cannot reach:

- `ddof` (`std::int64_t`, default `1`): the delta-degrees-of-freedom subtracted from `n`
  in the divisor. `ddof = 1` (the default under either overload) is the sample standard
  deviation; `ddof = 0` is the population standard deviation, dividing by the full
  observed count instead of `n - 1`.
- `min_count` (`std::int64_t`, default `1`): the minimum number of non-null observations
  a feature must have before it is assigned a real result at all; a feature with fewer
  observed values than `min_count` reports `NULL` regardless of `ddof`.

## Returns

`Shelf`
    One entry per participating numeric feature, labeled by feature name, holding that
    feature's standard deviation.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the sample standard deviation, skipping missing values (the default).

<!-- example: table/reference/dataframe/std_1.cpp -->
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

  auto spread = orders.std();
  std::cout << spread; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  1.870828693
     units  1.471960144
unit_price  580.5111971
  discount  0.03082207001
ptype: Series
```
<!-- /example -->

### Example 2

Disable null-skipping to see a missing value propagate.

<!-- example: table/reference/dataframe/std_2.cpp -->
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
  auto spread_strict = orders.std(Axis::Case, false);
  std::cout << spread_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  1.870828693
     units  1.471960144
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Use the `StatisticOptions` overload to compute the population standard deviation instead of the sample standard deviation.

<!-- example: table/reference/dataframe/std_3.cpp -->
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

  auto spread_population = orders.std(Axis::Case, population);
  std::cout << spread_population; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  1.707825128
     units  1.343709625
unit_price  519.2249994
  discount  0.0275680975
ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/std_4.cpp -->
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
    auto spread_strict = bad.std(Axis::Case, false);
  } catch (const pluss::Error& e) {
    std::cout << "std: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::var`](var.md): the variance this method's square root is computed from.
- [`DataFrame::mean`](mean.md): the center each deviation in this computation is measured
  from.
- [`DataFrame::describe`](describe.md): reports `std` alongside several other statistics
  in one call.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stack.html">
    <span class="label">Previous</span>
    <span class="title">stack</span>
  </a>
  <a class="next-link" href="sub.html">
    <span class="label">Next</span>
    <span class="title">sub</span>
  </a>
</div>


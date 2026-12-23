<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b67accad4c2b -->

# DataFrame::se

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::se(Axis axis = Axis::Case, ErrorTarget target = ErrorTarget::Mean, const StatisticOptions& options = {}) const
```

## What It Does

Reduces every numeric feature to the standard error of its mean (SEM) — the sample
standard deviation divided by the square root of the observation count,
`sqrt(variance / n)`. This measures how precisely each feature's sample mean
estimates the true population mean; a smaller `se()` means the mean is measured with
more precision (either lower spread, more observations, or both).

Only `ErrorTarget::Mean` is currently supported — `target` exists as a forward-looking
parameter, and passing anything else throws `"DataFrame::se: only ErrorTarget::Mean is
currently supported"`.

- `se()`'s result is labeled by feature name and prints like a small labeled
  `Series`, the same shape as [`var()`](var.md) and [`std()`](std.md)'s results.
- Non-numeric features never appear in the result.
- A feature with one observed value has no sample variance (0 divided by 1 - 1), so its
  standard error is `NaN`. A feature with no observed value, or fewer than `min_count`,
  reports `NULL`.
- Only `ErrorTarget::Mean` is currently supported; passing any other target throws.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) reduces down each feature's cases,
producing one standard error per feature. `Axis::Feature` reduces across each row's
features instead.

**target** (`ErrorTarget`, default `ErrorTarget::Mean`)

Which statistic's standard error to compute. Only `ErrorTarget::Mean` is currently
implemented.

**options** (`const StatisticOptions&`, default `{}`)

The same structured policy [`var()`](var.md) and [`std()`](std.md) accept:

- `ddof` (`std::int64_t`, default `1`): delta-degrees-of-freedom subtracted in the
  underlying variance's divisor — `ddof = 1` is the sample variance feeding this
  standard error.
- `min_count` (`std::int64_t`, default `1`): the minimum number of non-null
  observations a feature needs before it gets a real result rather than `NULL`.

## Returns

`Shelf`
    One entry per participating numeric feature, labeled by feature name, holding
    that feature's standard error of the mean.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the standard error of the mean for each numeric feature.

<!-- example: table/reference/dataframe/se_1.cpp -->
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

  auto standard_errors = orders.se();
  std::cout << standard_errors; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  0.7637626158
     units  0.6009252126
unit_price  259.6124997
  discount  0.01378404875
ptype: Series
```
<!-- /example -->

### Example 2

Standard errors across the features of each case instead of down each feature.

<!-- example: table/reference/dataframe/se_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.se(Axis::Feature) << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
0  0.5
1  0.5
2  2
ptype: Series
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/se_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.se(Axis::Feature) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::var`](var.md), [`DataFrame::std`](std.md): the variance and standard
  deviation this standard error is derived from.
- [`DataFrame::mean`](mean.md): the statistic whose precision `se()` measures.
- [`DataFrame::describe`](describe.md): a broader statistical summary that does not
  include the standard error directly.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="select.html">
    <span class="label">Next</span>
    <span class="title">select</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0bb9422320b9 -->

# DataFrame::sum

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::sum(Axis axis = Axis::Case, bool skipnull = true) const
```

## What It Does

Reduces every numeric feature to a single total, returning one `Shelf` whose entries
line up with the frame's numeric feature names — a column-wise sum, one number per
feature. Non-numeric features (`Note`, `Timeline`, `TimeIndex`) are skipped entirely
rather than coerced into a total that wouldn't mean anything.

Note the return type: `sum()` returns a `Shelf`, not a `DataFrame`. It behaves like a
labeled, one-dimensional result — printed the way a `Shelf`/`Series` prints, with each
feature name as its row label and a `ptype:` footer — not like the boxed, multi-column
table that `DataFrame`-returning methods produce.

- `sum()`'s result is labeled by feature name, not by case — printing it looks like a
  small labeled `Series`, not like a row from the source frame.
- Non-numeric features never appear in the result at all; they are not summed as `0` or
  reported as an error, they are simply absent from the returned `Shelf`.
- For a summary that also frees you from committing to one specific statistic, see
  [`describe()`](describe.md), which reports `sum`-adjacent statistics (`mean`, `std`,
  quartiles) all at once.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) sums down each feature's cases,
producing one total per feature — this is the usual reading, and the one shown below.
`Axis::Feature` sums across each row's features instead, producing one total per case.

**skipnull** (`bool`, default `true`)

Controls how a missing value affects that feature's total:

- `true` (the default): missing values are ignored; the total is the sum of whatever was
  actually observed for that feature.
- `false`: a single missing value in a feature poisons that feature's entire total,
  which comes back `NULL`.

## Returns

`Shelf`
    One entry per participating numeric feature, labeled by feature name, holding that
    feature's total.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sum every numeric feature, skipping missing values (the default).

<!-- example: table/reference/dataframe/sum_1.cpp -->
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

  auto totals = orders.sum();
  std::cout << totals; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  621
     units  17
unit_price  2757.5
  discount  0.4
ptype: Series
```
<!-- /example -->

### Example 2

Disable null-skipping to see a missing value propagate.

<!-- example: table/reference/dataframe/sum_2.cpp -->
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
  auto totals_strict = orders.sum(pluss::table::Axis::Case, false);
  std::cout << totals_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  621
     units  17
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/sum_3.cpp -->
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
    auto totals = bad.sum();
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::mean`](mean.md), [`DataFrame::std`](std.md), [`DataFrame::min`](min.md),
  [`DataFrame::max`](max.md): the other single-statistic feature reductions, sharing the
  same `axis` / `skipnull` shape.
- [`DataFrame::cumsum`](cumsum.md): a running total per case, instead of one final total
  per feature.
- [`DataFrame::describe`](describe.md): several statistics per feature in one call.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sub.html">
    <span class="label">Previous</span>
    <span class="title">sub</span>
  </a>
  <a class="next-link" href="tail.html">
    <span class="label">Next</span>
    <span class="title">tail</span>
  </a>
</div>


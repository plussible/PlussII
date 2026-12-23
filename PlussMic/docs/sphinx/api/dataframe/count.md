<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 690e480431c9 -->

# DataFrame::count

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::count(Axis axis = Axis::Case) const
```

## What It Does

Counts non-missing entries along the requested axis and returns one `Shelf` of
`Int64` counts. Unlike [`sum()`](sum.md), [`mean()`](mean.md), and the other numeric
reducers, `count()` does not skip non-numeric features — every feature in the frame
participates, because counting present-vs-missing cells doesn't require numeric
semantics the way averaging or summing does. There is also no `skipnull` parameter:
counting *is* the null-aware operation, so there is nothing to toggle.

- `count()`'s result is labeled by feature name (`Axis::Case`) or by case index
  (`Axis::Feature`), and prints like a small labeled `Series`, not like a row sliced
  from the source frame.
- Every feature participates regardless of type — `Series`, `Note`, `Timeline`, and
  `TimeIndex` columns are all counted. This is the one numeric-style reducer that does
  not restrict itself to numeric features.
- There is no `skipnull` parameter because there is nothing to skip: `count()` always
  reports the non-null count, never a poisoned `NULL` result.
- For counting distinct values rather than non-null ones, see
  [`ndistinct()`](ndistinct.md). For the most frequent values, see [`freq()`](freq.md).

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) counts down each feature's cases,
producing one count per feature — how many of that column's cells are non-null.
`Axis::Feature` counts across each row's features instead, producing one count per
case — how many of that row's cells (across every feature) are non-null.

## Returns

`Shelf`
    One `Int64` entry per feature (`Axis::Case`) or per case (`Axis::Feature`),
    holding the number of non-missing cells counted.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Count non-missing cells per feature, the default axis.

<!-- example: table/reference/dataframe/count_1.cpp -->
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

  auto counts = orders.count();
  std::cout << counts; std::cout << "\n";
  auto counts_explicit = orders.count(Axis::Case);
  std::cout << counts_explicit; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  6
     units  6
unit_price  5
  discount  5
ptype: Series

  order_id  6
     units  6
unit_price  5
  discount  5
ptype: Series
```
<!-- /example -->

### Example 2

Count non-missing features per case with `Axis::Feature`.

<!-- example: table/reference/dataframe/count_2.cpp -->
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
  auto counts_by_case = orders.count(Axis::Feature);
  std::cout << counts_by_case; std::cout << "\n";
  return 0;
}
```

Output

```text
0  4
1  4
2  3
3  4
4  4
5  3
ptype: Series
```
<!-- /example -->

### Example 3

`count()` includes non-numeric features — unlike `sum()` or `mean()`, a `Note` column is counted, not skipped.

<!-- example: table/reference/dataframe/count_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto status_valid = pluss::make_series({true, true, true, true, false, true}, pluss::ScalarType::Bool);
  auto orders_status = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
      {"status",     Shelf(pluss::make_note({"shipped", "shipped", "shipped", "shipped", "", "shipped"}), status_valid)},
  });

  auto counts_all = orders_status.count();
  std::cout << counts_all; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  6
     units  6
unit_price  5
  discount  5
    status  5
ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/count_4.cpp -->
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
    auto counts_by_case = bad.count(Axis::Feature);
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::sum`](sum.md), [`DataFrame::mean`](mean.md): numeric-only reducers that
  skip non-numeric features rather than counting them.
- [`DataFrame::ndistinct`](ndistinct.md): counts unique values instead of non-null ones.
- [`DataFrame::isnull`](isnull.md) / [`DataFrame::notnull`](notnull.md): the
  cell-by-cell mask this method effectively summarizes.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_with.html">
    <span class="label">Previous</span>
    <span class="title">corr_with</span>
  </a>
  <a class="next-link" href="count_kinds.html">
    <span class="label">Next</span>
    <span class="title">count_kinds</span>
  </a>
</div>


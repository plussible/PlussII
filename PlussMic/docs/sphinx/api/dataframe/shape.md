<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76c25b5d84d4 -->

# DataFrame::shape

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::pair<std::int64_t, std::int64_t> DataFrame::shape() const
```

## What It Does

Returns the frame's dimensions as a `(cases, features)` pair — the row count first, then
the column count. It is the cheapest possible way to answer "how big is this frame"
without printing the frame itself or walking any column data: both numbers come directly
from the frame's existing bookkeeping.

`shape()` is most useful as a quick assertion or log line in the middle of a pipeline —
confirming a `join()` produced the row count you expected, or that a `filter()` actually
narrowed anything — without the cost or noise of a full [`show()`](show.md).

- `shape().first == ncases()` and `shape().second == nfeatures()` always — `shape()` is
  a convenience pairing of those two accessors, not a separately computed value.
- Because `shape()` reads existing metadata rather than scanning column data, calling it
  repeatedly (for logging, assertions, or loop conditions) costs essentially nothing.

## Parameters

`None`

## Returns

`std::pair<std::int64_t, std::int64_t>`
    The first element is `ncases()` (row count); the second is `nfeatures()` (column
    count). `std::pair` has no built-in stream operator, so print the two numbers
    yourself (see the example) rather than trying to stream the pair directly.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read both dimensions with a structured binding.

<!-- example: table/reference/dataframe/shape_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
  });

  auto [cases, features] = orders.shape();
  std::cout << "cases: " << cases << ", features: " << features << "\n";
  return 0;
}
```

Output

```text
cases: 6, features: 4
```
<!-- /example -->

### Example 2

Use `shape()` as a cheap post-condition check after a transform.

<!-- example: table/reference/dataframe/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
  });
  auto filtered = orders.filter(orders.features("units") >= 3);
  auto [rows_after, cols_after] = filtered.shape();
  std::cout << "features kept: " << cols_after << "\n";  // filter() never changes the feature count
  std::cout << rows_after << " of " << orders.shape().first << " orders matched\n";
  return 0;
}
```

Output

```text
features kept: 4
3 of 6 orders matched
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto [cases, features] = bad.shape();
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ncases`](ncases.md) / [`DataFrame::nfeatures`](nfeatures.md): the two
  numbers individually.
- [`DataFrame::info`](info.md): shape plus dtypes, null counts, and memory in one report.
- [`DataFrame::features`](features.md): the actual feature names, when the count alone
  isn't enough.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set_.html">
    <span class="label">Previous</span>
    <span class="title">set_</span>
  </a>
  <a class="next-link" href="shift.html">
    <span class="label">Next</span>
    <span class="title">shift</span>
  </a>
</div>


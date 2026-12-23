<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bba76642e67f -->

# DataFrameLabelAccessor::notnull

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::notnull() const
```

## What It Does

Marks each row `true` where its case label is a genuine (non-null) value,
`false` where it's null — the exact logical negation of
[`isnull()`](isnull.md).

- Works regardless of whether the case labels are structured or a flat/default
  axis — it always inspects the flat displayed case-label shelf.

## Parameters

`None`

## Returns

`Shelf`
    A boolean shelf, one entry per row, `display_name` `"notnull"`, displayed
    against the case labels themselves.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A numeric case-label axis with one null.

<!-- example: table/reference/dataframe_label/notnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 0.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true})));

  auto out = readings.labels().notnull();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
  10  true
NULL  false
  30  true
Name: notnull, ptype: Series
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_label/notnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 0.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true})));
  DataFrame bad;
  try {
    auto out = bad.labels().notnull();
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

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/notnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({3.0, 2.0, 1.0}))}},
      Shelf(pluss::make_series({30.0, 0.0, 10.0}), pluss::make_series(std::vector<bool>{true, false, true})));

  auto out = readings.labels().notnull();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
  30  true
NULL  false
  10  true
Name: notnull, ptype: Series
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::isnull`](isnull.md): the exact logical negation of
  this method.
- [`DataFrameLabelAccessor::fillnull`](fillnull.md): replace nulls instead of
  just locating them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="names.html">
    <span class="label">Previous</span>
    <span class="title">names</span>
  </a>
  <a class="next-link" href="order.html">
    <span class="label">Next</span>
    <span class="title">order</span>
  </a>
</div>


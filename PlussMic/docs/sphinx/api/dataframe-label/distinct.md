<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3639db85e620 -->

# DataFrameLabelAccessor::distinct

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::distinct(bool dropnull = true) const
```

## What It Does

Returns the unique case-label values, in first-occurrence order. With
`dropnull = false`, a single `NULL` is kept (at the position of its first
occurrence) if any case label is null; with the default `dropnull = true`,
`NULL` is excluded entirely.

- This operates on the flat case-label shelf as a whole, even on a structured
  (multi-level) frame — it does not distinguish per level. Use
  [`levels()`](levels.md) for per-level distinct values.
- The result carries no display labels of its own; it prints with a plain
  default integer index.

## Parameters

**dropnull** (`bool`, default `true`)

Whether to exclude a null case label from the result. When `false`, at most one
`NULL` entry is kept.

## Returns

`Shelf`
    The distinct case-label values, in first-occurrence order.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Case labels with one repeated value.

<!-- example: table/reference/dataframe_label/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().distinct();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  west
2  north
Name: distinct, ptype: Note
```
<!-- /example -->

### Example 2

Pass `dropnull = false` to keep one `NULL` entry instead of excluding it.

<!-- example: table/reference/dataframe_label/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 150.0, 200.0, 90.0, 50.0}))}},
      Shelf(pluss::make_series({10.0, 0.0,
                                 20.0, 0.0, 10.0}), pluss::make_series(std::vector<bool>{true, false, true, false, true})));
  std::cout << readings; std::cout << "\n";

  auto without_null = readings.labels().distinct();
  std::cout << without_null; std::cout << "\n";

  auto with_null = readings.labels().distinct(false);
  std::cout << with_null; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | value
------------
10   | 100  
NULL | 150  
20   | 200  
NULL | 90   
10   | 50   
------------
[5 cs x 1 feat]
0  10
1  20
Name: distinct, ptype: Series

0  10
1  NULL
2  20
Name: distinct, ptype: Series
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_label/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 150.0, 200.0, 90.0, 50.0}))}},
      Shelf(pluss::make_series({10.0, 0.0,
                                 20.0, 0.0, 10.0}), pluss::make_series(std::vector<bool>{true, false, true, false, true})));
  DataFrame bad;
  try {
    auto without_null = bad.labels().distinct();
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::freq`](freq.md): the value counts behind this same
  deduplication.
- [`DataFrameLabelAccessor::levels`](levels.md): per-level distinct values for a
  structured frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diff.html">
    <span class="label">Previous</span>
    <span class="title">diff</span>
  </a>
  <a class="next-link" href="drop.html">
    <span class="label">Next</span>
    <span class="title">drop</span>
  </a>
</div>


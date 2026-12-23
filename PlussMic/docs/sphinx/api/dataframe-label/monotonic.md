<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ef58abf480e3 -->

# DataFrameLabelAccessor::monotonic

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
bool DataFrameLabelAccessor::monotonic(bool ascending = true, bool strict = false, bool nulls_last = true) const
```

## What It Does

Checks whether the flat case-label shelf is sorted, according to `ascending`
and `strict`. This always compares the full case label as one sequence — for
a structured (multi-level) frame it does **not** check per-level sortedness;
use [`depth()`](depth.md) for that.

- Operates on the flat case label as a single sequence, even on a structured
  frame — see [`depth()`](depth.md) for a per-level, lexicographic version of
  this same check.

## Parameters

**ascending** (`bool`, default `true`)

Check ascending order if `true`, descending if `false`.

**strict** (`bool`, default `false`)

If `true`, equal adjacent case labels fail the check (strictly increasing/
decreasing); if `false`, equal adjacent values are allowed.

**nulls_last** (`bool`, default `true`)

Where a null case label is expected to sort relative to real values.

## Returns

`bool`
    Whether the case labels satisfy the requested order.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

An unsorted case-label axis, and a sorted rearrangement of the same values.

<!-- example: table/reference/dataframe_label/monotonic_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  std::cout << labeled.labels().monotonic();

  auto sorted = labeled.labels().sort();
  std::cout << sorted.labels().monotonic();
  return 0;
}
```

Output

```text
01
```
<!-- /example -->

### Example 2

Use `strict = true` to reject equal adjacent case labels.

<!-- example: table/reference/dataframe_label/monotonic_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "north", "west"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  std::cout << labeled.labels().monotonic();
  std::cout << labeled.labels().monotonic(true, true);
  return 0;
}
```

Output

```text
10
```
<!-- /example -->

### Example 3

Pass `ascending = false` to check for descending order instead.

<!-- example: table/reference/dataframe_label/monotonic_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0}))}});
  auto labeled = orders.labels().set("region");

  std::cout << labeled.labels().monotonic();
  std::cout << labeled.labels().monotonic(false);
  return 0;
}
```

Output

```text
01
```
<!-- /example -->

### Example 4

Pass `nulls_last = false` to change where a null case label is expected to sort.

<!-- example: table/reference/dataframe_label/monotonic_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false})));
  std::cout << readings; std::cout << "\n";

  std::cout << readings.labels().monotonic();
  std::cout << readings.labels().monotonic(true, false, false);
  return 0;
}
```

Output

```text
============
     | value
------------
10   | 1    
20   | 2    
NULL | 3    
------------
[3 cs x 1 feat]
10
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_label/monotonic_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false})));
  DataFrame bad;
  try {
    std::cout << bad.labels().monotonic();
  } catch (const pluss::Error& e) {
    std::cout << "monotonic: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
monotonic: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::depth`](depth.md): the multi-level generalization
  of this check.
- [`DataFrameLabelAccessor::sort`](sort.md): make the case labels monotonic.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="names.html">
    <span class="label">Next</span>
    <span class="title">names</span>
  </a>
</div>


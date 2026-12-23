<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b04d98b8a1db -->

# DataFrameLabelAccessor::symdiff

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::symdiff(const Shelf& other) const
```

## What It Does

Treats the case labels and `other` as two sets of values, and returns the
labels present in **exactly one** of the two (the symmetric difference) —
deduplicated, in this accessor's first-occurrence order followed by `other`'s.

- Unlike [`diff()`](diff.md), `symdiff()` is symmetric: swapping the operands
  produces the same set of values (order may differ).
- Duplicates on either side are collapsed; the result never repeats a value.

## Parameters

**other** (`const Shelf&`)

The values to compare against.

## Returns

`Shelf`
    The distinct values found in exactly one of the two sides, `display_name`
    `"symdiff"`.

## Practical Examples

### Example 1

Symmetric difference between case labels with a repeat and another set.

<!-- example: table/reference/dataframe_label/symdiff_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"west", "south"}));
  auto out = labeled.labels().symdiff(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  north
2  south
Name: symdiff, ptype: Note
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/symdiff_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"north", "east", "west", "east"}))},
       {"sales",  Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"south", "west"}));
  auto out = labeled.labels().symdiff(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north
1  east
2  south
Name: symdiff, ptype: Note
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/symdiff_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "east", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({200.0, 150.0, 90.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"south", "west"}));
  auto out = labeled.labels().symdiff(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  north
2  south
Name: symdiff, ptype: Note
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::diff`](diff.md): the one-sided ("mine minus yours")
  set difference.
- [`DataFrameLabelAccessor::unite`](unite.md),
  [`DataFrameLabelAccessor::intersect`](intersect.md): the other set-algebra
  operations over case-label values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="swap.html">
    <span class="label">Previous</span>
    <span class="title">swap</span>
  </a>
  <a class="next-link" href="take.html">
    <span class="label">Next</span>
    <span class="title">take</span>
  </a>
</div>


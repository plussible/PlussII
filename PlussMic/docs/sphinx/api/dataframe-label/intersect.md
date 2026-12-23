<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b9d143acc12f -->

# DataFrameLabelAccessor::intersect

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::intersect(const Shelf& other) const
```

## What It Does

Treats the case labels and `other` as two sets of values, and returns the
labels present in **both** — deduplicated, in the case labels' own
first-occurrence order.

- Symmetric in *content* but not in *order*: `a.intersect(b)` and
  `b.intersect(a)` (thought of as sets) contain the same values, ordered by
  whichever side's first-occurrence order you called it from.
- Duplicates on either side are collapsed; the result never repeats a value.

## Parameters

**other** (`const Shelf&`)

The values to intersect with.

## Returns

`Shelf`
    The distinct case-label values also found in `other`, in first-occurrence
    order, `display_name` `"intersect"`.

## Practical Examples

### Example 1

Intersect case labels with a repeat against a target set.

<!-- example: table/reference/dataframe_label/intersect_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"west", "south", "north"}));
  auto out = labeled.labels().intersect(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  north
Name: intersect, ptype: Note
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/intersect_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"north", "east", "west", "east"}))},
       {"sales",  Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"north", "south", "west"}));
  auto out = labeled.labels().intersect(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north
1  west
Name: intersect, ptype: Note
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/intersect_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "east", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({200.0, 150.0, 90.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto other = Shelf(pluss::make_note({"south", "north", "west"}));
  auto out = labeled.labels().intersect(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  north
Name: intersect, ptype: Note
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::unite`](unite.md),
  [`DataFrameLabelAccessor::diff`](diff.md),
  [`DataFrameLabelAccessor::symdiff`](symdiff.md): the other set-algebra
  operations over case-label values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has.html">
    <span class="label">Previous</span>
    <span class="title">has</span>
  </a>
  <a class="next-link" href="isnull.html">
    <span class="label">Next</span>
    <span class="title">isnull</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b256071f1a3 -->

# DataFrameLabelAccessor::unite

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::unite(const Shelf& other) const
```

## What It Does

Treats the case labels and `other` as two sets of values, and returns their
union — deduplicated, this accessor's distinct values first (in
first-occurrence order), then `other`'s distinct values not already seen.

- Duplicates on either side are collapsed; the result never repeats a value.
- When the two operands share a common representable dtype (same `Series`
  scalar type, both numeric, or the same non-`Series` kind on the same
  platform), the result preserves that dtype and concatenates directly;
  otherwise it falls back to a `Note` of each value's string form.

## Parameters

**other** (`const Shelf&`)

The values to union with.

## Returns

`Shelf`
    The distinct values from both sides combined, `display_name` `"unite"`.

## Practical Examples

### Example 1

Union case labels with a repeat against another set with one overlapping value.

<!-- example: table/reference/dataframe_label/unite_1.cpp -->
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
  auto out = labeled.labels().unite(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  west
2  north
3  south
Name: unite, ptype: Note
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/unite_2.cpp -->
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
  auto out = labeled.labels().unite(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north
1  east
2  west
3  south
Name: unite, ptype: Note
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/unite_3.cpp -->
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
  auto out = labeled.labels().unite(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  east
2  north
3  south
Name: unite, ptype: Note
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::intersect`](intersect.md),
  [`DataFrameLabelAccessor::diff`](diff.md),
  [`DataFrameLabelAccessor::symdiff`](symdiff.md): the other set-algebra
  operations over case-label values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="values.html">
    <span class="label">Next</span>
    <span class="title">values</span>
  </a>
</div>


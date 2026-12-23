<!-- pluss-hand-authored -->

# ShelfLabelAccessor::intersect

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::intersect(const Shelf& other) const
```

## What It Does

Treats the bound shelf's case labels and `other` as two sets of values, and
returns the values present in **both** — deduplicated, in the case labels'
own first-occurrence order.

- Symmetric in *content* but not in *order*: `a.label().intersect(b)` and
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

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Intersect case labels with a repeat against a target set.

<!-- example: table/reference/shelf_label/intersect_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south", "north"}));
  auto out = tagged.label().intersect(other);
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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/intersect_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south", "north"}));
  Shelf bad;
  try {
    auto out = bad.label().intersect(other);
  } catch (const pluss::Error& e) {
    std::cout << "intersect: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
intersect: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/intersect_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto other = Shelf(pluss::make_note({"north", "south", "west"}));
  auto out = tagged.label().intersect(other);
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

## See Also

- [`ShelfLabelAccessor::unite`](unite.md),
  [`ShelfLabelAccessor::diff`](diff.md),
  [`ShelfLabelAccessor::symdiff`](symdiff.md): the other set-algebra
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


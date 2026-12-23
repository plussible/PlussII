<!-- pluss-hand-authored -->

# ShelfLabelAccessor::symdiff

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::symdiff(const Shelf& other) const
```

## What It Does

Treats the bound shelf's case labels and `other` as two sets of values, and
returns the values present in **exactly one** of the two (the symmetric
difference) — deduplicated, in this accessor's first-occurrence order
followed by `other`'s.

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

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Symmetric difference between case labels with a repeat and another set.

<!-- example: table/reference/shelf_label/symdiff_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south"}));
  auto out = tagged.label().symdiff(other);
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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/symdiff_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south"}));
  Shelf bad;
  try {
    auto out = bad.label().symdiff(other);
  } catch (const pluss::Error& e) {
    std::cout << "symdiff: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
symdiff: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/symdiff_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto other = Shelf(pluss::make_note({"south", "west"}));
  auto out = tagged.label().symdiff(other);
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

## See Also

- [`ShelfLabelAccessor::diff`](diff.md): the one-sided ("mine minus yours")
  set difference.
- [`ShelfLabelAccessor::unite`](unite.md),
  [`ShelfLabelAccessor::intersect`](intersect.md): the other set-algebra
  operations over case-label values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="take.html">
    <span class="label">Next</span>
    <span class="title">take</span>
  </a>
</div>


<!-- pluss-hand-authored -->

# ShelfLabelAccessor::diff

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::diff(const Shelf& other) const
```

## What It Does

Treats the bound shelf's case labels and `other` as two sets of values, and
returns the case-label values present in the case labels but **absent** from
`other` — deduplicated, in the case labels' own first-occurrence order.

- Duplicates in the case labels are collapsed; the result never repeats a
  value.
- Not symmetric: `a.label().diff(b)` and `b.diff(a)` generally differ, unlike
  [`intersect()`](intersect.md) which is symmetric in content.
- When the two operands share a common representable dtype (same `Series`
  scalar type, both numeric, or the same non-`Series` kind on the same
  platform), the result preserves that dtype and takes directly from the case
  labels; otherwise it falls back to a `Note` of each value's string form.

## Parameters

**other** (`const Shelf&`)

The values to subtract.

## Returns

`Shelf`
    The distinct case-label values not found in `other`, in first-occurrence
    order, `display_name` `"diff"`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Subtract a target set from case labels with a repeat.

<!-- example: table/reference/shelf_label/diff_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south"}));
  auto out = tagged.label().diff(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  north
Name: diff, ptype: Note
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/diff_2.cpp -->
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
    auto out = bad.label().diff(other);
  } catch (const pluss::Error& e) {
    std::cout << "diff: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
diff: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/diff_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto other = Shelf(pluss::make_note({"south", "west"}));
  auto out = tagged.label().diff(other);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north
1  east
Name: diff, ptype: Note
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::unite`](unite.md),
  [`ShelfLabelAccessor::intersect`](intersect.md),
  [`ShelfLabelAccessor::symdiff`](symdiff.md): the other set-algebra
  operations over case-label values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="align.html">
    <span class="label">Previous</span>
    <span class="title">align</span>
  </a>
  <a class="next-link" href="distinct.html">
    <span class="label">Next</span>
    <span class="title">distinct</span>
  </a>
</div>


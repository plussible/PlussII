<!-- pluss-hand-authored -->

# ShelfLabelAccessor::unite

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::unite(const Shelf& other) const
```

## What It Does

Treats the bound shelf's case labels and `other` as two sets of values, and
returns their union — deduplicated, this accessor's distinct values first (in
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

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Union case labels with a repeat against another set with one overlapping value.

<!-- example: table/reference/shelf_label/unite_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south"}));
  auto out = tagged.label().unite(other);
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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/unite_2.cpp -->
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
    auto out = bad.label().unite(other);
  } catch (const pluss::Error& e) {
    std::cout << "unite: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unite: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/unite_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto other = Shelf(pluss::make_note({"south", "west"}));
  auto out = tagged.label().unite(other);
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

## See Also

- [`ShelfLabelAccessor::intersect`](intersect.md),
  [`ShelfLabelAccessor::diff`](diff.md),
  [`ShelfLabelAccessor::symdiff`](symdiff.md): the other set-algebra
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


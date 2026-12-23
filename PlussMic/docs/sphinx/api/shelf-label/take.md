<!-- pluss-hand-authored -->

# ShelfLabelAccessor::take

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::take(pluss::RangeView<std::int64_t> indices) const
```

## What It Does

Selects case-label values at the given positions, in the order given —
positions may repeat or appear out of order. Returns the selected **values**
as a bare `Shelf`, not the bound shelf's own data at those positions.

- Returns the case-label **values** only — if the matching data rows are
  needed, call `Shelf::take` on the bound shelf itself with the same
  indices.
- Positions may repeat; there's no requirement that `indices` be sorted or
  unique.

## Parameters

**indices** (`pluss::RangeView<std::int64_t>`)

Positions to select, in the order the results should come back.

## Returns

`Shelf`
    The case-label values at those positions, plain default integer index.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Select positions out of order, with a repeat.

<!-- example: table/reference/shelf_label/take_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto out = tagged.label().take({2, 0, 3});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  east
2  north
ptype: Note
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/take_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().take({2, 0, 3});
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
take: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/take_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto out = tagged.label().take({2, 0, 3});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  north
2  east
ptype: Note
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::slice`](slice.md): a contiguous positional or
  label-bounded range, instead of an arbitrary position list.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="symdiff.html">
    <span class="label">Previous</span>
    <span class="title">symdiff</span>
  </a>
  <a class="next-link" href="unite.html">
    <span class="label">Next</span>
    <span class="title">unite</span>
  </a>
</div>


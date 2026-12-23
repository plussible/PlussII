<!-- pluss-hand-authored -->

# ShelfLabelAccessor::range

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::range() const
```

## What It Does

Replaces the bound shelf's case labels with an explicit default integer
range (`0, 1, 2, ...`) — a direct forward to `Shelf::rangelbl()`. Visually
identical to a shelf that never had case labels set at all, but — unlike
[`reset()`](reset.md) — [`has()`](has.md) reports `true` afterward, since
`range()` actively attaches a labels shelf rather than clearing one.

- Produces the same visible `0, 1, 2, ...` display as a never-labeled shelf,
  but [`has()`](has.md) reports `true` afterward — see
  [`reset()`](reset.md) for the version that leaves `has()` `false`.
- Identical to calling `Shelf::rangelbl()` directly.

## Parameters

`None`

## Returns

`Shelf`
    A new shelf, holding the same values as `*this`, with an explicit
    default integer range as its case labels.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Reset custom labels back to a plain range, and confirm `has()` still reports `true`.

<!-- example: table/reference/shelf_label/range_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0}))
                    .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  std::cout << tagged; std::cout << "\n";

  auto ranged = tagged.label().range();
  std::cout << ranged; std::cout << "\n";
  std::cout << ranged.label().has();
  return 0;
}
```

Output

```text
a  100
b  200
c  150
ptype: Series

0  100
1  200
2  150
ptype: Series

1
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/range_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0}))
                    .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  Shelf bad;
  try {
    auto ranged = bad.label().range();
  } catch (const pluss::Error& e) {
    std::cout << "range: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
range: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/range_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"c", "b", "a"})));
  std::cout << tagged; std::cout << "\n";

  auto ranged = tagged.label().range();
  std::cout << ranged; std::cout << "\n";
  std::cout << ranged.label().has();
  return 0;
}
```

Output

```text
c  150
b  200
a  100
ptype: Series

0  150
1  200
2  100
ptype: Series

1
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::reset`](reset.md): visually identical result, but
  clears case labels entirely rather than attaching a range.
- [`ShelfLabelAccessor::set`](set.md): attach arbitrary case labels instead
  of the default range.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pos.html">
    <span class="label">Previous</span>
    <span class="title">pos</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>


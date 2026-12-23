<!-- pluss-hand-authored -->

# ShelfLabelAccessor::reset

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::reset() const
```

## What It Does

Clears the bound shelf's case labels entirely — a direct forward to
`Shelf::clear_caselbl()`. Unlike [`range()`](range.md), which *attaches* an
explicit default-range labels shelf, `reset()` removes the case-label
attachment altogether, so the shelf displays with the default `0, 1, 2, ...`
positions computed on the fly rather than stored.

- Produces the same visible `0, 1, 2, ...` display as [`range()`](range.md),
  but [`has()`](has.md) reports `false` afterward.
- Identical to calling `Shelf::clear_caselbl()` directly.

## Parameters

`None`

## Returns

`Shelf`
    A new shelf, holding the same values as `*this`, with no case labels
    attached.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Clear custom labels, and confirm `has()` now reports `false`.

<!-- example: table/reference/shelf_label/reset_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0}))
                    .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  std::cout << tagged; std::cout << "\n";

  auto plain = tagged.label().reset();
  std::cout << plain; std::cout << "\n";
  std::cout << plain.label().has();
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

0
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/reset_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0}))
                    .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  Shelf bad;
  try {
    auto plain = bad.label().reset();
  } catch (const pluss::Error& e) {
    std::cout << "reset: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reset: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/reset_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"c", "b", "a"})));
  std::cout << tagged; std::cout << "\n";

  auto plain = tagged.label().reset();
  std::cout << plain; std::cout << "\n";
  std::cout << plain.label().has();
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

0
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::range`](range.md): visually identical result, but
  actively attaches a default-range labels shelf rather than clearing one.
- [`ShelfLabelAccessor::set`](set.md): the operation `reset()` undoes.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="repeated.html">
    <span class="label">Previous</span>
    <span class="title">repeated</span>
  </a>
  <a class="next-link" href="set.html">
    <span class="label">Next</span>
    <span class="title">set</span>
  </a>
</div>


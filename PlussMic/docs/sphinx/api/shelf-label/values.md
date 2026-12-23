<!-- pluss-hand-authored -->

# ShelfLabelAccessor::values

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::values() const
```

## What It Does

Returns the bound shelf's case labels as a standalone `Shelf` — a direct
forward to `Shelf::caselbl()`. Case labels are a separate companion
sequence of row labels that can ride alongside a shelf's own values (the same
concept `DataFrameLabelAccessor` exposes for a whole frame's leftmost display
column, just here attached to a single `Shelf`).

- Always defined: every shelf has case labels of some kind, even if they're
  just the default integer range.
- Identical to calling `Shelf::caselbl()` directly.

## Parameters

`None`

## Returns

`Shelf`
    The case labels, as a bare `Shelf`. If no case labels have ever been set,
    this is the default integer range (`0, 1, 2, ...`).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the default range labels back, then attach custom labels and read those instead.

<!-- example: table/reference/shelf_label/values_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0}));
  std::cout << sales.label().values();

  auto tagged = sales.label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  std::cout << tagged.label().values();
  return 0;
}
```

Output

```text
0  0
1  1
2  2
ptype: Series
0  a
1  b
2  c
ptype: Note
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/values_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0}));
  Shelf bad;
  try {
    std::cout << bad.label().values();
  } catch (const pluss::Error& e) {
    std::cout << "values: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
values: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/values_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({150.0, 200.0, 100.0}));
  std::cout << sales.label().values();

  auto tagged = sales.label().set(Shelf(pluss::make_note({"c", "b", "a"})));
  std::cout << tagged.label().values();
  return 0;
}
```

Output

```text
0  0
1  1
2  2
ptype: Series
0  c
1  b
2  a
ptype: Note
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::set`](set.md): attach new case labels.
- [`ShelfLabelAccessor::has`](has.md): whether case labels have been
  explicitly set at all.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unite.html">
    <span class="label">Previous</span>
    <span class="title">unite</span>
  </a>
</div>


<!-- pluss-hand-authored -->

# ShelfLabelAccessor::has

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
bool ShelfLabelAccessor::has() const
Shelf ShelfLabelAccessor::has(const Shelf& values) const
```

## What It Does

Two unrelated questions share this name:

- **`has()`** (no arguments) answers a structural question: have case labels
  ever been explicitly attached to this shelf (via [`set()`](set.md) or a
  derived operation), as opposed to still sitting at the default integer
  range? A direct forward to `Shelf::has_caselbl()`.
- **`has(values)`** answers an elementwise membership question over the
  **case labels themselves** (not the shelf's own data): for each row, is
  its case label equal to *any* of `values`? The result keeps the same case
  labels as `*this`, `display_name` `"has"`.

- The no-argument overload is purely structural — it says nothing about
  whether any particular label value is present.
- `has(values)` tests the case labels, not the shelf's own data — for a
  membership test over the data itself, use `Shelf::has()` directly.
- Identical to calling `Shelf::has_caselbl()` (no-argument overload)
  directly.

## Parameters

**values** (`const Shelf&`, one overload)

A collection of values; each row's case label is tested for membership
against all of them.

## Returns

`bool`
    (No-argument overload) Whether case labels have been explicitly set.

`Shelf`
    (`values`-taking overload) A `Bool` shelf, one entry per row, with the
    same case labels as `*this`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check structural state before and after attaching labels.

<!-- example: table/reference/shelf_label/has_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}));
  std::cout << sales.label().has();

  auto tagged = sales.label().set(
      Shelf(pluss::make_note({"east", "west", "east", "north"})));
  std::cout << tagged.label().has();
  return 0;
}
```

Output

```text
01
```
<!-- /example -->

### Example 2

Elementwise membership against several values, testing the case labels rather than `tagged`'s own numeric data.

<!-- example: table/reference/shelf_label/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}));
  auto tagged = sales.label().set(
      Shelf(pluss::make_note({"east", "west", "east", "north"})));
  auto in_set = tagged.label().has(Shelf(pluss::make_note({"west", "north"})));
  std::cout << in_set; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  false
 west  true
 east  false
north  true
Name: has, ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/has_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}));
  Shelf bad;
  try {
    std::cout << bad.label().has();
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::set`](set.md): the operation that turns `has()` from
  `false` to `true`.
- [`ShelfLabelAccessor::pos`](pos.md),
  [`ShelfLabelAccessor::find`](find.md): locate *where* a label value
  occurs, rather than just whether it does.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="intersect.html">
    <span class="label">Next</span>
    <span class="title">intersect</span>
  </a>
</div>


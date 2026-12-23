<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dc616ec7c7fe -->

# Shelf::unname

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::unname() const
```

## What It Does

Removes an attached name from the shelf, returning a new shelf with no name — the
inverse of [`name(value)`](name.md)'s setter overload. The underlying values, validity
mask, and row labels are all carried over unchanged; only the name is cleared.

- Non-mutating — always returns a new `Shelf`, even when there was no name to remove.
- After `unname()`, [`named()`](named.md) reports `false` and [`name()`](name.md)'s getter
  throws again.
- Values, validity mask, and row labels are unaffected — only the name is cleared.

## Parameters

`None`

## Returns

`Shelf`
    A new shelf with no name attached, everything else unchanged. Non-mutating — the
    source shelf is never modified, even if it had no name to begin with.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Attach a name, then remove it.

<!-- example: table/reference/shelf/unname_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto named_balance = balance.name("balance");

  std::cout << named_balance.named();

  auto unnamed_again = named_balance.unname();

  std::cout << unnamed_again.named();
  return 0;
}
```

Output

```text
10
```
<!-- /example -->

### Example 2

Calling `unname()` on a shelf that already has no name is a no-op; it still returns a valid (still-unnamed) copy rather than throwing.

<!-- example: table/reference/shelf/unname_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto still_unnamed = balance.unname();

  std::cout << still_unnamed.named();
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/unname_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  Shelf bad;
  try {
    auto still_unnamed = bad.unname();
  } catch (const pluss::Error& e) {
    std::cout << "unname: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unname: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::name`](name.md): attach a name (the setter overload this method reverses).
- [`Shelf::named`](named.md): check whether a name is currently attached.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
  <a class="next-link" href="upper.html">
    <span class="label">Next</span>
    <span class="title">upper</span>
  </a>
</div>


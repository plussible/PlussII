<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 38313d83a287 -->

# Shelf::kind

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfKind Shelf::kind() const
```

## What It Does

Returns the `ShelfKind` value identifying which payload family a shelf
currently stores: `Series` (numeric/bool), `Note` (text), `Timeline`, or
`TimeIndex`. This is the typed form; [`ptype()`](ptype.md) returns the same
information as a human-readable string (`"Series"`, `"Note"`, `"Timeline"`,
`"TimeIndex"`) — use `kind()` for `switch`/comparison logic in C++ and `ptype()` when
you just want to display or print the family name.

Every payload-kind-specific method (the string family, the temporal accessors, and
so on) checks `kind()` internally and throws when it doesn't match — this is the
same check surfaced as, for example, `"Shelf::upper: expected Note payload"`.

- Calling `kind()` on an undefined shelf throws `"Shelf: undefined handle"`.
- Every method restricted to one payload family checks `kind()` first and throws a
  method-specific message when it doesn't match.

## Parameters

`None`

## Returns

`ShelfKind`
    One of `ShelfKind::Series`, `ShelfKind::Note`, `ShelfKind::Timeline`,
    `ShelfKind::TimeIndex`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`kind()` reflects the constructor used, regardless of the actual values stored.

<!-- example: table/reference/shelf/kind_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto text = Shelf(pluss::make_note({"a", "b"}));
  auto dates = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << (numeric.kind() == ShelfKind::Series) << "\n";
  std::cout << (text.kind() == ShelfKind::Note) << "\n";
  std::cout << (dates.kind() == ShelfKind::Timeline);
  return 0;
}
```

Output

```text
1
1
1
```
<!-- /example -->

### Example 2

`kind()` drives the exact "wrong payload" throw every kind-specific method raises.

<!-- example: table/reference/shelf/kind_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    auto bad = numeric.upper();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::upper: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/kind_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto text = Shelf(pluss::make_note({"a", "b"}));
  auto dates = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));
  Shelf bad;
  try {
    std::cout << (bad.kind() == ShelfKind::Series) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kind: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kind: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ptype`](ptype.md): the same information as a display string.
- [`Shelf::dtype`](dtype.md): the more specific concrete storage dtype within a
  kind (e.g. which `Series` scalar type).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>


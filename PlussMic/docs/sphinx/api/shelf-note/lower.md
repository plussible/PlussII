<!-- pluss-hand-authored -->

# ShelfNoteAccessor::lower

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::lower() const
```

## What It Does

Lowercases every character in the bound shelf's cells — the classic normalization
step before a case-insensitive comparison, a grouping key that shouldn't be split by
casing accidents, or a lookup against a canonical lowercase reference list. A direct
forward to [`Shelf::lower()`](../shelf/lower.md). Requires the bound shelf to be
`Note`-kind.

```{note} ASCII vs. Unicode case mapping
On plain ASCII text, `lower()` behaves exactly as you'd expect. Non-ASCII case
mapping depends on whether this build links the optional Unicode backend (GNU
libunistring).
```

- `ShelfNoteAccessor::lower()` is a one-line forward to
  [`Shelf::lower()`](../shelf/lower.md) — identical behavior and throws.
- A null cell on input stays null on output.
- For the opposite transform, see [`upper()`](upper.md). For a comparison-oriented
  case normalization, see [`casefold()`](casefold.md).

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, with every character
    lowercased.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lowercase a text shelf via the accessor.

<!-- example: table/reference/shelf_note/lower_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  auto out = cities.nt().lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  accra
1  tema
2  kumasi
ptype: Note
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws — the same message [`Shelf::lower()`](../shelf/lower.md) produces directly.

<!-- example: table/reference/shelf_note/lower_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().lower();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::lower: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/lower_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  Shelf bad;
  try {
    auto out = bad.nt().lower();
  } catch (const pluss::Error& e) {
    std::cout << "lower: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lower: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::lower`](../shelf/lower.md): the direct, non-accessor form this method
  forwards to.
- [`ShelfNoteAccessor::upper`](upper.md): the inverse transform.
- [`ShelfNoteAccessor::casefold`](casefold.md): case folding intended for
  comparison rather than display.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="length.html">
    <span class="label">Previous</span>
    <span class="title">length</span>
  </a>
  <a class="next-link" href="lstrip.html">
    <span class="label">Next</span>
    <span class="title">lstrip</span>
  </a>
</div>


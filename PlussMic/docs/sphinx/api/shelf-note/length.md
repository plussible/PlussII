<!-- pluss-hand-authored -->

# ShelfNoteAccessor::length

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::length() const
```

## What It Does

Replaces the bound shelf with its character count, as an `Int64` `Series`-kind
shelf — a direct forward to [`Shelf::length()`](../shelf/length.md). Requires the
bound shelf to be `Note`-kind.

```{important} Counts Unicode codepoints, not bytes
`length()` counts *characters* (Unicode codepoints), not raw UTF-8 storage bytes.
For plain ASCII text the two are identical — but any character outside the ASCII
range is encoded as more than one byte in UTF-8 while still counting as exactly one
character.
```

- `ShelfNoteAccessor::length()` is a one-line forward to
  [`Shelf::length()`](../shelf/length.md) — identical behavior and throws.
- Changes the payload kind from `Note` to `Series` (`Int64`).
- Counts Unicode codepoints, not raw UTF-8 storage bytes.
- A null cell on input stays null on output.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind (`Int64`) shelf, same length as the bound shelf, holding
    each cell's character count.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Character count of a plain ASCII text shelf.

<!-- example: table/reference/shelf_note/length_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  auto out = cities.nt().length();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  5
1  4
2  6
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws — the same message [`Shelf::length()`](../shelf/length.md) produces directly.

<!-- example: table/reference/shelf_note/length_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().length();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::length: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/length_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  Shelf bad;
  try {
    auto out = bad.nt().length();
  } catch (const pluss::Error& e) {
    std::cout << "length: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
length: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::length`](../shelf/length.md): the direct, non-accessor form this
  method forwards to.
- [`ShelfNoteAccessor::pad`](pad.md): uses the same character-count notion of
  "width."
- [`ShelfNoteAccessor::chars`](chars.md): slice out a character range instead of
  counting.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="indicate.html">
    <span class="label">Previous</span>
    <span class="title">indicate</span>
  </a>
  <a class="next-link" href="lower.html">
    <span class="label">Next</span>
    <span class="title">lower</span>
  </a>
</div>


<!-- pluss-hand-authored -->

# ShelfNoteAccessor::fullmatch

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::fullmatch(std::string_view pattern) const
```

## What It Does

Checks each cell of the bound shelf against a regular expression, requiring
`pattern` to match the **entire** cell's text — not just a prefix, the way
[`matches()`](matches.md) does. A direct forward to
[`Shelf::fullmatch()`](../shelf/fullmatch.md). Requires the bound shelf to be
`Note`-kind.

- `ShelfNoteAccessor::fullmatch()` is a one-line forward to
  [`Shelf::fullmatch()`](../shelf/fullmatch.md) — identical behavior and throws.
- An invalid regex pattern throws at call time.
- Changes the payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.

## Parameters

**pattern** (`std::string_view`)

A regular expression (ECMAScript-flavored, via `std::regex`).

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf, holding the
    elementwise full-match result.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Only a cell that's fully consumed by the pattern counts as `true`.

<!-- example: table/reference/shelf_note/fullmatch_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "SKU-42", "SKU-4"}));
  auto out = codes.nt().fullmatch("SKU-[0-9]{2}");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws — the same message [`Shelf::fullmatch()`](../shelf/fullmatch.md) produces directly.

<!-- example: table/reference/shelf_note/fullmatch_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().fullmatch("1");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::fullmatch: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/fullmatch_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "SKU-42", "SKU-4"}));
  Shelf bad;
  try {
    auto out = bad.nt().fullmatch("SKU-[0-9]{2}");
  } catch (const pluss::Error& e) {
    std::cout << "fullmatch: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fullmatch: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::fullmatch`](../shelf/fullmatch.md): the direct, non-accessor form this
  method forwards to.
- [`ShelfNoteAccessor::matches`](matches.md): the prefix-only counterpart.
- [`ShelfNoteAccessor::extract`](extract.md): pull out capture groups instead of
  just a boolean result.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="findall.html">
    <span class="label">Previous</span>
    <span class="title">findall</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>


<!-- pluss-hand-authored -->

# ShelfNoteAccessor::ends

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::ends(std::string_view suffix) const
```

## What It Does

Checks the bound shelf's cells for a literal, case-sensitive suffix match,
replacing each cell with a `Bool` — `true` where the cell's text ends with
`suffix`, `false` where it doesn't. A direct forward to
[`Shelf::ends()`](../shelf/ends.md); the mirror image of [`starts()`](starts.md).
Requires the bound shelf to be `Note`-kind.

- `ShelfNoteAccessor::ends()` is a one-line forward to
  [`Shelf::ends()`](../shelf/ends.md) — identical behavior and throws.
- Case-sensitive, literal comparison only — no regex mode.
- Changes the payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.

## Parameters

**suffix** (`std::string_view`)

The literal text to check for at the end of each cell. An empty suffix matches every
non-null cell.

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf, holding the
    elementwise suffix check.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check a filenames shelf for a literal, case-sensitive suffix.

<!-- example: table/reference/shelf_note/ends_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  auto out = files.nt().ends(".pdf");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 2

Case-insensitive suffix matching by normalizing first.

<!-- example: table/reference/shelf_note/ends_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  auto out2 = files.nt().lower().nt().ends(".pdf");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 3

A non-`Note` shelf throws — the same message [`Shelf::ends()`](../shelf/ends.md) produces directly.

<!-- example: table/reference/shelf_note/ends_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().ends("1");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::ends: expected Note payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/ends_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  Shelf bad;
  try {
    auto out = bad.nt().ends(".pdf");
  } catch (const pluss::Error& e) {
    std::cout << "ends: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ends: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ends`](../shelf/ends.md): the direct, non-accessor form this method
  forwards to.
- [`ShelfNoteAccessor::starts`](starts.md): the same check anchored at the start
  instead of the end.
- [`ShelfNoteAccessor::lower`](lower.md) / [`ShelfNoteAccessor::casefold`](casefold.md):
  normalize case ahead of a case-insensitive suffix check.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
  <a class="next-link" href="extract.html">
    <span class="label">Next</span>
    <span class="title">extract</span>
  </a>
</div>


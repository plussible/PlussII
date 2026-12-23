<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2f29acbe43e8 -->

# Shelf::ends

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::ends(std::string_view suffix) const
```

## What It Does

Checks a `Note` (string) shelf's cells for a literal, case-sensitive suffix match,
replacing each cell with a `Bool` — `true` where the cell's text ends with
`suffix`, `false` where it doesn't. The mirror image of [`starts()`](starts.md):
same single-overload, no-options shape, anchored at the end instead of the
beginning. Requires the shelf to be `Note`-kind.

- Case-sensitive, literal comparison only — no regex mode. See Example 2 for the
  normalize-then-check pattern that works around this.
- Changes the shelf's payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.

## Parameters

**suffix** (`std::string_view`)

The literal text to check for at the end of each cell. An empty suffix matches every
non-null cell.

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as `*this`, holding the
    elementwise suffix check.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check a filenames shelf for a literal, case-sensitive suffix.

<!-- example: table/reference/shelf/ends_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  auto out = files.ends(".pdf");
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

<!-- example: table/reference/shelf/ends_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  auto out2 = files.lower().ends(".pdf");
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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/ends_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = Shelf(pluss::make_note({"report.pdf", "notes.PDF", "summary.docx"}));
  Shelf bad;
  try {
    auto out = bad.ends(".pdf");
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

- [`Shelf::starts`](starts.md): the same check anchored at the start instead of
  the end.
- [`Shelf::lower`](lower.md) / [`Shelf::casefold`](casefold.md): normalize case
  ahead of a case-insensitive suffix check.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>


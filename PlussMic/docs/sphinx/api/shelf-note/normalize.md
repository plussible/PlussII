<!-- pluss-hand-authored -->

# ShelfNoteAccessor::normalize

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::normalize(UnicodeForm form = UnicodeForm::NFC) const
```

## What It Does

Rewrites each cell of the bound shelf into a canonical Unicode normalization
form — the standard fix for text that looks identical on screen but compares
unequal because it was encoded with a different sequence of combining characters
(e.g. `"é"` as one precomposed codepoint vs. `"e"` + a combining acute accent). A
direct forward to [`Shelf::normalize()`](../shelf/normalize.md). Requires the
bound shelf to be `Note`-kind.

- `ShelfNoteAccessor::normalize()` is a one-line forward to
  [`Shelf::normalize()`](../shelf/normalize.md) — identical behavior and throws.
- Requires the optional Unicode backend (GNU libunistring) to be linked into this
  build; without it, non-ASCII normalization is unavailable.
- A null cell on input stays null on output.
- Normalizing is a good idea before any equality comparison, `has()`/`matches()`
  search, or grouping key built from user-entered or externally-sourced text.

## Parameters

**form** (`UnicodeForm`, default `UnicodeForm::NFC`)

Which of the four standard Unicode normalization forms to apply: `NFC`
(canonical composition — the default, and the one most comparisons want), `NFD`
(canonical decomposition), `NFKC` (compatibility composition), or `NFKD`
(compatibility decomposition).

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, with each cell
    rewritten into the requested normalization form.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two visually identical strings, encoded differently, become byte-for-byte identical after normalization.

<!-- example: table/reference/shelf_note/normalize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // "café" - "e" + a combining acute accent (decomposed form)
  auto decomposed = Shelf(pluss::make_note({"café"}));
  auto out = decomposed.nt().normalize();  // -> "café" as one precomposed codepoint
  std::cout << (out == Shelf(pluss::make_note({"café"})));
  return 0;
}
```

Output

```text
0  true
ptype: Series
```
<!-- /example -->

### Example 2

Requesting `NFD` explicitly decomposes precomposed characters instead.

<!-- example: table/reference/shelf_note/normalize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto decomposed = Shelf(pluss::make_note({"café"}));
  auto precomposed = Shelf(pluss::make_note({"café"}));
  auto out2 = precomposed.nt().normalize(UnicodeForm::NFD);
  std::cout << (out2 == decomposed);
  return 0;
}
```

Output

```text
0  true
ptype: Series
```
<!-- /example -->

### Example 3

A non-`Note` shelf throws — the same message [`Shelf::normalize()`](../shelf/normalize.md) produces directly.

<!-- example: table/reference/shelf_note/normalize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().normalize();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::normalize: expected Note payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/normalize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // "café" - "e" + a combining acute accent (decomposed form)
  auto decomposed = Shelf(pluss::make_note({"café"}));
  Shelf bad;
  try {
    auto out = bad.nt().normalize();
  } catch (const pluss::Error& e) {
    std::cout << "normalize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
normalize: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::normalize`](../shelf/normalize.md): the direct, non-accessor form
  this method forwards to.
- [`ShelfNoteAccessor::casefold`](casefold.md): case-insensitive comparison
  normalization — a complementary, not overlapping, concern.
- [`ShelfNoteAccessor::encode`](encode.md): byte-level re-encoding, distinct
  from Unicode form normalization.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="matches.html">
    <span class="label">Previous</span>
    <span class="title">matches</span>
  </a>
  <a class="next-link" href="pad.html">
    <span class="label">Next</span>
    <span class="title">pad</span>
  </a>
</div>


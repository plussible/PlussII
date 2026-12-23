<!-- pluss-hand-authored -->

# ShelfNoteAccessor::titlecase

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::titlecase() const
```

## What It Does

Capitalizes the first letter of every "word" in the bound shelf's cells and
lowercases the rest — a direct forward to
[`Shelf::titlecase()`](../shelf/titlecase.md). Requires the bound shelf to be
`Note`-kind. The classic display-formatting transform for names, addresses, or
titles typed in inconsistent casing.

```{warning} Word-boundary detection resets on *any* non-alphanumeric character
`titlecase()` decides where a new "word" starts the usual title-casing way: a word boundary is any position right after a
non-alphanumeric character (space, hyphen, apostrophe, digit-to-letter
transitions), not just whitespace. An apostrophe inside a contraction resets the
boundary too, so `"don't"` titlecases to `"Don'T"`, not `"Don't"` — see
Example 2.
```

- `ShelfNoteAccessor::titlecase()` is a one-line forward to
  [`Shelf::titlecase()`](../shelf/titlecase.md) — identical behavior and
  throws.
- A null cell on input stays null on output.
- Word-boundary detection resets on *any* non-alphanumeric character, not just
  whitespace — see the warning above.

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, with every cell's
    text title-cased.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The common case: clean, space-separated words title-case exactly as expected.

<!-- example: table/reference/shelf_note/titlecase_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = Shelf(pluss::make_note(
      {"accra central market", "east legon", "north kaneshie"}));
  auto out = places.nt().titlecase();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Accra Central Market
1  East Legon
2  North Kaneshie
ptype: Note
```
<!-- /example -->

### Example 2

The word-boundary quirk in action: apostrophes and hyphens reset the "start of a word" detector.

<!-- example: table/reference/shelf_note/titlecase_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = Shelf(pluss::make_note({"don't stop", "co-op bank"}));
  auto out2 = phrases.nt().titlecase();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Don't Stop
1  Co-Op Bank
ptype: Note
```
<!-- /example -->

### Example 3

A non-`Note` shelf throws — the same message [`Shelf::titlecase()`](../shelf/titlecase.md) produces directly.

<!-- example: table/reference/shelf_note/titlecase_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().titlecase();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::titlecase: expected Note payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/titlecase_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = Shelf(pluss::make_note(
      {"accra central market", "east legon", "north kaneshie"}));
  Shelf bad;
  try {
    auto out = bad.nt().titlecase();
  } catch (const pluss::Error& e) {
    std::cout << "titlecase: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
titlecase: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::titlecase`](../shelf/titlecase.md): the direct, non-accessor form
  this method forwards to.
- [`ShelfNoteAccessor::lower`](lower.md) /
  [`ShelfNoteAccessor::upper`](upper.md): whole-cell case transforms,
  unaffected by word boundaries.
- [`ShelfNoteAccessor::replace`](replace.md): a way to patch up specific known
  quirks in a `titlecase()` result.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="strip.html">
    <span class="label">Previous</span>
    <span class="title">strip</span>
  </a>
  <a class="next-link" href="upper.html">
    <span class="label">Next</span>
    <span class="title">upper</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 82114b654aa2 -->

# Shelf::titlecase

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::titlecase() const
```

## What It Does

Capitalizes the first letter of every "word" in a `Note` (string) shelf's cells and
lowercases the rest — the classic display-formatting transform for names,
addresses, or titles typed in all-lowercase or inconsistent casing. Requires the
shelf to be `Note`-kind.

```{warning} Word-boundary detection resets on *any* non-alphanumeric character
`titlecase()` decides where a new "word" starts the way a title-casing rule normally does: a word boundary is any position right after a non-alphanumeric character
(space, hyphen, apostrophe, digit-to-letter transitions — anything that isn't a
letter or digit), not just whitespace. This means an apostrophe inside a contraction
resets the boundary too, so `"don't"` titlecases to `"Don'T"`, not `"Don't"` — see
Example 2. This is a well-known quirk of this style of word-boundary detection, not
a bug specific to this implementation.
```

- A null cell on input stays null on output.
- Word-boundary detection resets on *any* non-alphanumeric character, not just
  whitespace — see the warning above.

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, with every cell's text
    title-cased.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The common case: clean, space-separated words title-case exactly as expected.

<!-- example: table/reference/shelf/titlecase_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = Shelf(pluss::make_note(
      {"accra central market", "east legon", "north kaneshie"}));
  auto out = places.titlecase();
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

<!-- example: table/reference/shelf/titlecase_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = Shelf(pluss::make_note(
      {"don't stop", "rock 'n' roll", "co-op bank"}));
  auto out2 = phrases.titlecase();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Don't Stop
1  Rock 'N' Roll
2  Co-Op Bank
ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/titlecase_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = Shelf(pluss::make_note(
      {"don't stop", "rock 'n' roll", "co-op bank"}));
  Shelf bad;
  try {
    auto out2 = bad.titlecase();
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

- [`Shelf::lower`](lower.md) / [`Shelf::upper`](upper.md): whole-cell case
  transforms, unaffected by word boundaries.
- [`Shelf::replace`](replace.md): a way to patch up specific known quirks in a
  `titlecase()` result.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="tl.html">
    <span class="label">Next</span>
    <span class="title">tl</span>
  </a>
</div>


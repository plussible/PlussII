<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e42330833a14 -->

# DataFrameNoteAccessor::titlecase

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::titlecase() const
```

## What It Does

Capitalizes the first letter of every "word" in every selected text
feature's cells and lowercases the rest — the classic display-formatting
transform for names, addresses, or titles typed in all-lowercase or
inconsistent casing.

```{warning} Word-boundary detection resets on *any* non-alphanumeric character
`titlecase()` decides where a new "word" starts the usual title-casing way: a word boundary is any position right after a
non-alphanumeric character (space, hyphen, apostrophe, digit-to-letter
transitions, punctuation — anything that isn't a letter or digit), not just
whitespace. This means an apostrophe inside a contraction resets the
boundary too, so `"don't"` titlecases to `"Don'T"`, not `"Don't"` — see
Example 2. This is a well-known quirk of this style of word-boundary
detection, not a bug specific to this implementation, but it's worth knowing
before running `titlecase()` over free-text data that contains contractions,
hyphenated words, or embedded digits.
```

Like every method on this accessor, `titlecase()` applies to **every feature
the accessor was built with** in one call — see [`strip()`](strip.md) for
the shared mechanic and how null cells pass through unaffected.

- Applies to every feature the accessor was built with, in one call — see
  [`strip()`](strip.md)'s Notes for the mechanics shared by every method on
  this accessor.
- A null cell on input stays null on output.
- Word-boundary detection resets on *any* non-alphanumeric character, not
  just whitespace — see the warning above and Example 2.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with every selected feature's text title-cased.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The common case: clean, space-separated words title-case exactly as expected.

<!-- example: table/reference/dataframe_note/titlecase_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = DataFrame({
      {"name", Shelf(pluss::make_note(
          {"accra central market", "east legon", "north kaneshie"}))},
  });
  std::cout << places; std::cout << "\n";

  auto out = places.nt().titlecase();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | name                
---------------------------
0    | accra central market
1    | east legon          
2    | north kaneshie      
---------------------------
[3 cs x 1 feat]
===========================
     | name                
---------------------------
0    | Accra Central Market
1    | East Legon          
2    | North Kaneshie      
---------------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The word-boundary quirk in action: apostrophes and hyphens reset the "start of a word" detector, capitalizing letters most people wouldn't expect.

<!-- example: table/reference/dataframe_note/titlecase_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = DataFrame({
      {"phrase", Shelf(pluss::make_note(
          {"don't stop", "rock 'n' roll", "co-op bank"}))},
  });
  std::cout << phrases; std::cout << "\n";

  auto out2 = phrases.nt().titlecase();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | phrase       
--------------------
0    | don't stop   
1    | rock 'n' roll
2    | co-op bank   
--------------------
[3 cs x 1 feat]
====================
     | phrase       
--------------------
0    | Don't Stop   
1    | Rock 'N' Roll
2    | Co-Op Bank   
--------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/titlecase_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = DataFrame({
      {"name", Shelf(pluss::make_note(
          {"accra central market", "east legon", "north kaneshie"}))},
  });
  DataFrame bad;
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
titlecase: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::lower`](lower.md) / [`DataFrameNoteAccessor::upper`](upper.md):
  whole-cell case transforms, unaffected by word boundaries.
- [`DataFrameNoteAccessor::replace`](replace.md): a way to patch up specific
  known quirks in a `titlecase()` result.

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


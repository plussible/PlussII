<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 60c530c39095 -->

# DataFrameNoteAccessor::normalize

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::normalize(UnicodeForm form = UnicodeForm::NFC) const
```

## What It Does

Applies Unicode text normalization to every selected feature's cells,
choosing one of the four standard Unicode Normalization Forms via `form`:

### `UnicodeForm` values

| Value | Numeric value | Description |
|---|---|---|
| `NFC` | `0` | Canonical Decomposition, followed by Canonical Composition |
| `NFD` | `1` | Canonical Decomposition |
| `NFKC` | `2` | Compatibility Decomposition, followed by Canonical Composition |
| `NFKD` | `3` | Compatibility Decomposition |

Normalization matters for text that might contain the same visible
character represented in more than one way — most commonly, a precomposed
accented letter (`é` as a single codepoint) versus a base letter plus a
combining mark (`e` + a combining acute accent, two codepoints that render
identically). Two byte-for-byte-different strings can look identical and
still compare unequal with a plain [`eq()`](../dataframe/eq.md); running
both through the same normalization form first makes such comparisons
consistent.

```{important} Requires the optional Unicode backend (GNU libunistring) for anything beyond plain ASCII
`normalize()`'s real behavior depends entirely on whether this build links
libunistring:
- **With the backend**: all four forms are fully implemented via the
  standard `uninorm_normalize` routine, correctly handling precomposed and
  decomposed Unicode text.
- **Without the backend**: `normalize()` still accepts pure-ASCII input —
  and, since plain ASCII has no combining marks, ligatures, or
  compatibility characters to normalize in the first place, every form
  behaves as an identity transform and returns the input unchanged (see
  Example 1). But any **non-ASCII** input throws
  `"Note::normalize: non-ASCII text requires a Unicode backend"` — there is
  no partial or best-effort fallback for non-ASCII text.

Confirm this build's Unicode support before relying on `normalize()` for
any text that might contain non-ASCII characters.
```

- All four `UnicodeForm` values are identity transforms on pure ASCII
  text, with or without the Unicode backend.
- Non-ASCII input throws outright when this build lacks libunistring —
  there is no partial fallback. See the important callout above.
- Applies to every feature the accessor was built with, in one call — see
  [`strip()`](strip.md)'s Notes for the mechanics shared by every method on
  this accessor.
- A null cell on input stays null on output.

## Parameters

**form** (`UnicodeForm`, default `UnicodeForm::NFC`)

Which normalization form to apply: `NFC`, `NFD`, `NFKC`, or `NFKD`.

## Returns

`DataFrame`
    A new frame with every selected feature's text normalized to the
    requested form.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Plain ASCII text under the default form (`NFC`) — a no-op, since ASCII has nothing to normalize, and this behavior holds regardless of whether this build links the Unicode backend.

<!-- example: table/reference/dataframe_note/normalize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto titles = DataFrame({
      {"title", Shelf(pluss::make_note(
          {"Hello World", "ASCII text only", "x"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  std::cout << titles; std::cout << "\n";

  auto out1 = titles.nt().normalize();
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
======================
     | title          
----------------------
0    | Hello World    
1    | ASCII text only
2    | NULL           
----------------------
[3 cs x 1 feat]
======================
     | title          
----------------------
0    | Hello World    
1    | ASCII text only
2    | NULL           
----------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Explicitly requesting each of the four forms on the same ASCII input — all four produce the identical result, since the distinctions between NFC/NFD/NFKC/NFKD only matter for text containing decomposable or compatibility characters, none of which plain ASCII has.

<!-- example: table/reference/dataframe_note/normalize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto titles = DataFrame({
      {"title", Shelf(pluss::make_note(
          {"Hello World", "ASCII text only", "x"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  auto nfc = titles.nt().normalize(UnicodeForm::NFC);
  auto nfd = titles.nt().normalize(UnicodeForm::NFD);
  auto nfkc = titles.nt().normalize(UnicodeForm::NFKC);
  auto nfkd = titles.nt().normalize(UnicodeForm::NFKD);
  // nfc, nfd, nfkc, and nfkd are all identical to titles here.
  std::cout << nfkd << "\n";
  return 0;
}
```

Output

```text
======================
     | title          
----------------------
0    | Hello World    
1    | ASCII text only
2    | NULL           
----------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Non-ASCII text goes through the chosen form. `NFKC` replaces the ligature `ﬁ` in the first cell with the two letters `fi` and leaves the already composed `é` of the second cell as it is. A build without the Unicode backend prints the error text instead (see the important callout above).

<!-- example: table/reference/dataframe_note/normalize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"word", Shelf(pluss::make_note(std::vector<std::string>{"\xEF\xAC\x81ne", "caf\xC3\xA9"}))},
  });
  try {
    auto folded = words.nt().normalize(UnicodeForm::NFKC);
    std::cout << folded << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
===========
     | word
-----------
0    | fine
1    | café
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/normalize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto titles = DataFrame({
      {"title", Shelf(pluss::make_note(
          {"Hello World", "ASCII text only", "x"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().normalize();
  } catch (const pluss::Error& e) {
    std::cout << "normalize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
normalize: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::casefold`](casefold.md): a related
  build-dependent Unicode operation, with the same libunistring caveat.
- [`DataFrame::eq`](../dataframe/eq.md): the comparison operation
  normalization is usually a preprocessing step for.
- [`DataFrameNoteAccessor::encode`](encode.md): byte-level encodings, unlike
  `normalize()`'s codepoint-level text transform.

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


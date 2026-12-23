<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0cdcb81c5a52 -->

# Shelf::normalize

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::normalize(UnicodeForm form = UnicodeForm::NFC) const
```

## What It Does

Applies Unicode text normalization to every cell of a `Note` (string) shelf,
choosing one of the four standard Unicode Normalization Forms via `form`. Requires
the shelf to be `Note`-kind.

### `UnicodeForm` values

| Value | Numeric value | Description |
|---|---|---|
| `NFC` | `0` | Canonical Decomposition, followed by Canonical Composition |
| `NFD` | `1` | Canonical Decomposition |
| `NFKC` | `2` | Compatibility Decomposition, followed by Canonical Composition |
| `NFKD` | `3` | Compatibility Decomposition |

Normalization matters for text that might contain the same visible character
represented in more than one way — most commonly, a precomposed accented letter (`é`
as a single codepoint) versus a base letter plus a combining mark (`e` + a combining
acute accent, two codepoints that render identically). Two byte-for-byte-different
strings can look identical and still compare unequal with a plain [`eq()`](eq.md);
running both through the same normalization form first makes such comparisons
consistent.

```{important} Requires the optional Unicode backend (GNU libunistring) for anything beyond plain ASCII
`normalize()`'s real behavior depends entirely on whether this build links
libunistring:
- **With the backend**: all four forms are fully implemented via the standard
  `uninorm_normalize` routine, correctly handling precomposed and decomposed Unicode
  text.
- **Without the backend**: `normalize()` still accepts pure-ASCII input — and, since
  plain ASCII has no combining marks, ligatures, or compatibility characters to
  normalize in the first place, every form behaves as an identity transform and
  returns the input unchanged (see Example 1). But any **non-ASCII** input throws
  `"Note::normalize: non-ASCII text requires a Unicode backend"` — there is no
  partial or best-effort fallback for non-ASCII text.

Confirm this build's Unicode support before relying on `normalize()` for any text
that might contain non-ASCII characters.
```

- Requires the calling shelf to be `Note`-kind.
- All four `UnicodeForm` values are identity transforms on pure ASCII text, with or
  without the Unicode backend.
- Non-ASCII input throws outright when this build lacks libunistring — there is no
  partial fallback. See the important callout above.
- A null cell on input stays null on output.

## Parameters

**form** (`UnicodeForm`, default `UnicodeForm::NFC`)

Which normalization form to apply: `NFC`, `NFD`, `NFKC`, or `NFKD`.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, holding the normalized text.

## Practical Examples

### Example 1

Plain ASCII text under the default form (`NFC`) — a no-op, since ASCII has nothing to normalize, and this behavior holds regardless of whether this build links the Unicode backend.

<!-- example: table/reference/shelf/normalize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto titles = Shelf(pluss::make_note({"Hello World", "ASCII text only", "x"}),
      pluss::make_series(std::vector<bool>{true, true, false}));
  std::cout << titles; std::cout << "\n";

  auto out1 = titles.normalize();
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Hello World
1  ASCII text only
2  NULL
ptype: Note

0  Hello World
1  ASCII text only
2  NULL
ptype: Note
```
<!-- /example -->

### Example 2

Explicitly requesting each of the four forms on the same ASCII input — all four produce the identical result, since the distinctions between NFC/NFD/NFKC/NFKD only matter for text containing decomposable or compatibility characters, none of which plain ASCII has.

<!-- example: table/reference/shelf/normalize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto titles = Shelf(pluss::make_note({"Hello World", "ASCII text only", "x"}),
      pluss::make_series(std::vector<bool>{true, true, false}));
  auto nfc = titles.normalize(UnicodeForm::NFC);
  auto nfd = titles.normalize(UnicodeForm::NFD);
  auto nfkc = titles.normalize(UnicodeForm::NFKC);
  auto nfkd = titles.normalize(UnicodeForm::NFKD);
  // nfc, nfd, nfkc, and nfkd are all identical to titles here.
  std::cout << nfkd << "\n";
  return 0;
}
```

Output

```text
0  Hello World
1  ASCII text only
2  NULL
ptype: Note
```
<!-- /example -->

### Example 3

Non-ASCII text goes through the chosen form. `NFKC` replaces the ligature `ﬁ` in the first cell with the two letters `fi` and leaves the already composed `é` of the second cell as it is. A build without the Unicode backend prints the error text instead (see the important callout above).

<!-- example: table/reference/shelf/normalize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"\xEF\xAC\x81ne", "caf\xC3\xA9"}));
  try {
    auto folded = words.normalize(UnicodeForm::NFKC);
    std::cout << folded << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  fine
1  café
ptype: Note
```
<!-- /example -->

### Example 4

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/normalize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.normalize();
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

## See Also

- [`Shelf::casefold`](casefold.md): a related build-dependent Unicode operation,
  with the same libunistring caveat.
- [`Shelf::eq`](eq.md): the comparison operation normalization is usually a
  preprocessing step for.
- [`Shelf::encode`](encode.md): byte-level encodings, unlike `normalize()`'s
  codepoint-level text transform.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nnull.html">
    <span class="label">Previous</span>
    <span class="title">nnull</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>


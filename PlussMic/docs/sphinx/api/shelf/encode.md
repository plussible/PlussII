<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5fa3ad710d3 -->

# Shelf::encode

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::encode(std::string_view encoding = "base64") const
```

## What It Does

Replaces every cell of a `Note` (string) shelf with an encoded form of its raw
bytes, choosing between three schemes via the `encoding` argument: `"base64"` (the
default), `"hex"`, or `"url"`. Requires the shelf to be `Note`-kind. Unlike most
methods in this family, `encode()` doesn't validate its argument against a fixed list —
any other string throws.

- **`"base64"`**: standard Base64 (RFC 4648), using the classic alphabet (`A`-`Z`,
  `a`-`z`, `0`-`9`, `+`, `/`) with `=` padding to a multiple of 4 output characters.
- **`"hex"`**: lowercase hexadecimal, two characters per input byte (so the output is
  always exactly twice as long as the input, in bytes).
- **`"url"`**: percent-encoding (RFC 3986) — letters, digits, and `-`, `_`, `.`, `~`
  pass through unchanged; every other byte becomes `%XX` with two **uppercase** hex
  digits.

```{note} Encode only — no decode()
`Shelf` exposes `encode()` but no corresponding `decode()`. There's no built-in way
to reverse the transform on a `Shelf`.
```

- Requires the calling shelf to be `Note`-kind.
- Encodes raw bytes, not Unicode codepoints — for ASCII text, "bytes" and
  "characters" coincide, but multi-byte UTF-8 characters encode as their full
  multi-byte sequence, not as one unit.
- `"hex"` output is always lowercase; `"url"` percent-escapes use uppercase hex
  digits — the two schemes intentionally differ in this convention, matching common
  real-world usage of each format.
- Stays `Note`-kind (text in, text out) — unlike [`length()`](length.md), which
  switches to `Series`.
- A null cell on input stays null on output.
- No matching `decode()` exists — see the note above.

## Parameters

**encoding** (`std::string_view`, default `"base64"`)

Which scheme to apply: `"base64"`, `"hex"`, or `"url"`. Any other value throws
`"Shelf::encode: encoding must be base64, hex, or url"`.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, holding the encoded text.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default: `encode()` with no argument uses Base64.

<!-- example: table/reference/shelf/encode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out1 = payloads.encode();
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  QWNjcmEgTWFsbA==
1  NTAlIG9mZiE=
2  cGF0aC90by9maWxl
3  NULL
ptype: Note
```
<!-- /example -->

### Example 2

`"hex"`: two lowercase hex digits per input byte.

<!-- example: table/reference/shelf/encode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = payloads.encode("hex");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  4163637261204d616c6c
1  353025206f666621
2  706174682f746f2f66696~
3  NULL
ptype: Note
```
<!-- /example -->

### Example 3

`"url"`: percent-encode everything outside the unreserved set, using uppercase hex digits after the `%`.

<!-- example: table/reference/shelf/encode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out3 = payloads.encode("url");
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Accra%20Mall
1  50%25%20off%21
2  path%2Fto%2Ffile
3  NULL
ptype: Note
```
<!-- /example -->

### Example 4

An unrecognized `encoding` argument throws immediately.

<!-- example: table/reference/shelf/encode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = payloads.encode("base32");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::encode: encoding must be base64, hex, or url
```
<!-- /example -->

### Example 5

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/encode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.encode();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::encode: expected Note payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/encode_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out1 = bad.encode();
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
encode: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::length`](length.md): count characters instead of encoding them.
- [`Shelf::replace`](replace.md): a more general text transform, useful for ad-hoc
  escaping needs `encode()` doesn't cover.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicated.html">
    <span class="label">Previous</span>
    <span class="title">duplicated</span>
  </a>
  <a class="next-link" href="ends.html">
    <span class="label">Next</span>
    <span class="title">ends</span>
  </a>
</div>


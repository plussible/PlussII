<!-- pluss-hand-authored -->

# ShelfNoteAccessor::encode

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::encode(std::string_view encoding = "base64") const
```

## What It Does

Replaces every cell of the bound shelf with an encoded form of its raw bytes,
choosing between three schemes via the `encoding` argument: `"base64"` (the
default), `"hex"`, or `"url"` — a direct forward to
[`Shelf::encode()`](../shelf/encode.md). Requires the bound shelf to be
`Note`-kind. Unlike most methods in this family, `encode()` doesn't validate its
argument against a fixed list — any other string throws.

- **`"base64"`**: standard Base64 (RFC 4648), using the classic alphabet (`A`-`Z`,
  `a`-`z`, `0`-`9`, `+`, `/`) with `=` padding to a multiple of 4 output characters.
- **`"hex"`**: lowercase hexadecimal, two characters per input byte.
- **`"url"`**: percent-encoding (RFC 3986) — letters, digits, and `-`, `_`, `.`, `~`
  pass through unchanged; every other byte becomes `%XX` with two **uppercase** hex
  digits.

```{note} Encode only — no decode()
There's no built-in way to reverse the transform through this accessor.
```

- `ShelfNoteAccessor::encode()` is a one-line forward to
  [`Shelf::encode()`](../shelf/encode.md) — identical behavior and throws.
- Encodes raw bytes, not Unicode codepoints.
- `"hex"` output is always lowercase; `"url"` percent-escapes use uppercase hex
  digits.
- Stays `Note`-kind (text in, text out).
- A null cell on input stays null on output.

## Parameters

**encoding** (`std::string_view`, default `"base64"`)

Which scheme to apply: `"base64"`, `"hex"`, or `"url"`. Any other value throws.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as the bound shelf, holding the encoded
    text.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default: `encode()` with no argument uses Base64.

<!-- example: table/reference/shelf_note/encode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out1 = payloads.nt().encode();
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

<!-- example: table/reference/shelf_note/encode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = payloads.nt().encode("hex");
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

An unrecognized `encoding` argument throws immediately.

<!-- example: table/reference/shelf_note/encode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = payloads.nt().encode("base32");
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

### Example 4

A non-`Note` shelf throws — the same message [`Shelf::encode()`](../shelf/encode.md) produces directly.

<!-- example: table/reference/shelf_note/encode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().encode();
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

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/encode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out1 = bad.nt().encode();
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

- [`Shelf::encode`](../shelf/encode.md): the direct, non-accessor form this method
  forwards to.
- [`ShelfNoteAccessor::length`](length.md): count characters instead of encoding
  them.
- [`ShelfNoteAccessor::replace`](replace.md): a more general text transform.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count.html">
    <span class="label">Previous</span>
    <span class="title">count</span>
  </a>
  <a class="next-link" href="ends.html">
    <span class="label">Next</span>
    <span class="title">ends</span>
  </a>
</div>


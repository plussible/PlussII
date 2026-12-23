<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f2fe51f7eacd -->

# DataFrameNoteAccessor::encode

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::encode(std::string_view encoding = "base64") const
```

## What It Does

Replaces every selected text feature's cells with an encoded form of their
raw bytes, choosing between three schemes via the `encoding` argument:
`"base64"` (the default), `"hex"`, or `"url"`. Unlike most methods on this
accessor, `encode()` doesn't validate its argument against a fixed list — any
other string throws.

- **`"base64"`**: standard Base64 (RFC 4648), using the classic alphabet
  (`A`-`Z`, `a`-`z`, `0`-`9`, `+`, `/`) with `=` padding to a multiple of 4
  output characters.
- **`"hex"`**: lowercase hexadecimal, two characters per input byte (so the
  output is always exactly twice as long as the input, in bytes).
- **`"url"`**: percent-encoding (RFC 3986) — letters, digits, and
  `-`, `_`, `.`, `~` pass through unchanged; every other byte becomes
  `%XX` with two **uppercase** hex digits.

```{note} Encode only — no decode() on this accessor
This accessor exposes `encode()` but no corresponding `decode()`. There's
no built-in way to reverse the transform through `DataFrameNoteAccessor`
itself.
```

- Encodes raw bytes, not Unicode codepoints — for ASCII text, "bytes" and
  "characters" coincide, but multi-byte UTF-8 characters encode as their
  full multi-byte sequence, not as one unit.
- `"hex"` output is always lowercase; `"url"` percent-escapes use uppercase
  hex digits — the two schemes intentionally differ in this convention,
  matching common real-world usage of each format.
- Changes the feature's payload kind but stays `Note` (text in, text out) —
  unlike [`length()`](length.md), which switches to `Series`.
- A null cell on input stays null on output.
- No matching `decode()` exists on this accessor — see the note above.

## Parameters

**encoding** (`std::string_view`, default `"base64"`)

Which scheme to apply: `"base64"`, `"hex"`, or `"url"`. Any other value
throws `"Shelf::encode: encoding must be base64, hex, or url"`.

## Returns

`DataFrame`
    A new frame with every selected feature's text replaced by its encoded
    form.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default: `encode()` with no argument uses Base64.

<!-- example: table/reference/dataframe_note/encode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out1 = payloads.nt().encode();
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
===============
     | text    
---------------
0    | SGk=    
1    | UGx1c3Mh
2    | YSBiL2M=
3    | NULL    
---------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

`"hex"`: two lowercase hex digits per input byte.

<!-- example: table/reference/dataframe_note/encode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = payloads.nt().encode("hex");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | text        
-------------------
0    | 4869        
1    | 506c75737321
2    | 6120622f63  
3    | NULL        
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

`"url"`: percent-encode everything outside the unreserved set, using uppercase hex digits after the `%`.

<!-- example: table/reference/dataframe_note/encode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out3 = payloads.nt().encode("url");
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
================
     | text     
----------------
0    | Hi       
1    | Pluss%21 
2    | a%20b%2Fc
3    | NULL     
----------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

An unrecognized `encoding` argument throws immediately.

<!-- example: table/reference/dataframe_note/encode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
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

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/encode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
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
encode: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::length`](length.md): count characters instead of
  encoding them.
- [`DataFrameNoteAccessor::replace`](replace.md): a more general text
  transform, useful for ad-hoc escaping needs `encode()` doesn't cover.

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


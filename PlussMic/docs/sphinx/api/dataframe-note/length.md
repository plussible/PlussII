<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 41176cbdad04 -->

# DataFrameNoteAccessor::length

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::length() const
```

## What It Does

Replaces every selected text feature with its character count, as an `Int64`
`Series` — same feature name, same row order, but the feature's payload kind
changes from `Note` to `Series`. Unlike most of this accessor's methods,
`length()` doesn't return text at all.

```{important} Counts Unicode codepoints, not bytes
`length()` counts *characters* (Unicode codepoints), not raw UTF-8 storage
bytes. For plain ASCII text the two are identical, so this distinction is
invisible — but any character outside the ASCII range (an accented letter, a
currency symbol, an emoji, and so on) is encoded as more than one byte in
UTF-8 while still counting as exactly one character. See Example 2.
```

- Changes the feature's payload kind from `Note` to `Series` (`Int64`) — chain
  a numeric operation (comparison, [`bucketize()`](../dataframe/bucketize.md),
  arithmetic) directly onto the result if needed.
- Counts Unicode codepoints, not raw UTF-8 storage bytes — see the caveat and
  Example 2 above.
- A null cell on input stays null on output, same as every other method on
  this accessor.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with every selected feature replaced by its `Int64`
    character count; every other feature is left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Character count of a plain ASCII text feature.

<!-- example: table/reference/dataframe_note/length_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << cities; std::cout << "\n";

  auto out = cities.nt().length();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | city  
-------------
0    | Accra 
1    | Tema  
2    | Kumasi
-------------
[3 cs x 1 feat]
===========
     | city
-----------
0    | 5   
1    | 4   
2    | 6   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Codepoints, not bytes: a cell containing a multi-byte UTF-8 character still counts as just the characters a person would see.

<!-- example: table/reference/dataframe_note/length_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labels = DataFrame({
      {"label", Shelf(pluss::make_note({"Price: \xE2\x82\xAC""50", "Cost: $20", "Fee: \xC2\xA3""5"}))},
  });

  auto out2 = labels.nt().length();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | label
------------
0    | 10   
1    | 9    
2    | 7    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/length_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.nt().length();
  } catch (const pluss::Error& e) {
    std::cout << "length: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
length: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::pad`](pad.md): uses the same character-count
  notion of "width" when padding text to a target length.
- [`DataFrameNoteAccessor::chars`](chars.md): slice out a character range
  instead of just counting characters.
- [`DataFrame::bucketize`](../dataframe/bucketize.md): a natural next step —
  bin the resulting lengths into bands.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="indicate.html">
    <span class="label">Previous</span>
    <span class="title">indicate</span>
  </a>
  <a class="next-link" href="lower.html">
    <span class="label">Next</span>
    <span class="title">lower</span>
  </a>
</div>


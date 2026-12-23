<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a484d4652204 -->

# DataFrameNoteAccessor::upper

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::upper() const
```

## What It Does

Uppercases every character in every selected text feature's cells, returning
a new frame — the mirror image of [`lower()`](lower.md). Common uses include
normalizing free-typed codes or abbreviations (`"gh"`, `"Gh"`, `"GH"` all
becoming `"GH"`) before comparing or grouping by them, or matching a display
convention that expects codes in all caps.

Like every method on this accessor, `upper()` applies to **every feature the
accessor was built with** in one call — see [`strip()`](strip.md) for the
full explanation of that shared mechanic and how null cells pass through
unaffected.

```{note} ASCII vs. Unicode case mapping
Exactly the same caveat as [`lower()`](lower.md): on ASCII text, `A`-`Z`
mapping is unambiguous and always available; correct handling of accented or
non-Latin uppercase mapping depends on whether this build links the optional
Unicode backend (GNU libunistring).
```

- Applies to every feature the accessor was built with, in one call — see
  [`strip()`](strip.md)'s Notes for the mechanics shared by every method on
  this accessor.
- A null cell on input stays null on output.
- For the opposite transform, see [`lower()`](lower.md).

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with every selected feature's text uppercased; every
    non-alphabetic character is left exactly as it was.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Uppercase two text features in one call, with a null cell preserved.

<!-- example: table/reference/dataframe_note/upper_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Accra", "tema", "Kumasi"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));

  auto out = orders.nt().upper();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | city   code  
--------------------
p1   | ACCRA  GH-001
p2   | TEMA   GH-002
p3   | NULL   GH-003
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/upper_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Accra", "tema", "Kumasi"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  DataFrame bad;
  try {
    auto out = bad.nt().upper();
  } catch (const pluss::Error& e) {
    std::cout << "upper: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
upper: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_note/upper_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Kumasi", "tema", "Accra"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"GH-003", "Gh-002", "gh-001"}))},
  }, Shelf(pluss::make_note({"p3", "p2", "p1"})));

  auto out = orders.nt().upper();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | city    code  
---------------------
p3   | KUMASI  GH-003
p2   | TEMA    GH-002
p1   | NULL    GH-001
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::lower`](lower.md): the inverse transform.
- [`DataFrameNoteAccessor::casefold`](casefold.md): case folding intended for
  comparison rather than display.
- [`DataFrameNoteAccessor::titlecase`](titlecase.md): capitalize just the
  first letter of each word instead of every letter.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="titlecase.html">
    <span class="label">Previous</span>
    <span class="title">titlecase</span>
  </a>
</div>


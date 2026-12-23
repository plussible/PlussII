<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eeee3606e6e6 -->

# DataFrameNoteAccessor::lower

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::lower() const
```

## What It Does

Lowercases every character in every selected text feature's cells, returning
a new frame — the classic normalization step before a case-insensitive
comparison, a `group()` key that shouldn't be split by casing accidents,
or a lookup against a canonical lowercase reference list.

Like every method on this accessor, `lower()` applies to **every feature the
accessor was built with** in one call — see [`strip()`](strip.md) for the
full explanation of that shared mechanic (including the two ways to reach
the accessor) and how null cells pass through unaffected.

```{note} ASCII vs. Unicode case mapping
On plain ASCII text, `lower()` behaves exactly as you'd expect: `A`-`Z`
becomes `a`-`z`, everything else is untouched. Non-ASCII (accented Latin,
Cyrillic, Greek, and so on) case mapping depends on whether this build was
linked against the optional Unicode backend (GNU libunistring); when it
isn't, `lower()` only recognizes ASCII letters and leaves non-ASCII bytes as
they are (or, depending on build configuration, rejects them). Confirm your
build's Unicode support before relying on `lower()` for non-Latin or
accented text.
```

- Applies to every feature the accessor was built with, in one call — see
  [`strip()`](strip.md)'s Notes for the mechanics shared by every method on
  this accessor.
- A null cell on input stays null on output.
- For the opposite transform, see [`upper()`](upper.md). For a stricter,
  Unicode-aware case-insensitive comparison basis, see
  [`casefold()`](casefold.md).

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with every selected feature's text lowercased; every
    non-alphabetic character (digits, punctuation, whitespace) is left
    exactly as it was.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lowercase two text features in one call, with a null cell preserved.

<!-- example: table/reference/dataframe_note/lower_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Accra", "TEMA", "Kumasi"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"GH-001", "Gh-002", "gh-003"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  std::cout << orders; std::cout << "\n";

  auto out = orders.nt().lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | city   code  
--------------------
p1   | Accra  GH-001
p2   | TEMA   Gh-002
p3   | NULL   gh-003
--------------------
[3 cs x 2 feat]
====================
     | city   code  
--------------------
p1   | accra  gh-001
p2   | tema   gh-002
p3   | NULL   gh-003
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/lower_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Accra", "TEMA", "Kumasi"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"GH-001", "Gh-002", "gh-003"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  DataFrame bad;
  try {
    auto out = bad.nt().lower();
  } catch (const pluss::Error& e) {
    std::cout << "lower: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lower: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_note/lower_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Kumasi", "TEMA", "Accra"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"gh-003", "Gh-002", "GH-001"}))},
  }, Shelf(pluss::make_note({"p3", "p2", "p1"})));
  std::cout << orders; std::cout << "\n";

  auto out = orders.nt().lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | city    code  
---------------------
p3   | Kumasi  gh-003
p2   | TEMA    Gh-002
p1   | NULL    GH-001
---------------------
[3 cs x 2 feat]
=====================
     | city    code  
---------------------
p3   | kumasi  gh-003
p2   | tema    gh-002
p1   | NULL    gh-001
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::upper`](upper.md): the inverse transform.
- [`DataFrameNoteAccessor::casefold`](casefold.md): case folding intended for
  comparison rather than display, and how it differs from `lower()`.
- [`DataFrameNoteAccessor::titlecase`](titlecase.md): capitalize the first
  letter of each word instead of lowercasing everything.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="length.html">
    <span class="label">Previous</span>
    <span class="title">length</span>
  </a>
  <a class="next-link" href="lstrip.html">
    <span class="label">Next</span>
    <span class="title">lstrip</span>
  </a>
</div>


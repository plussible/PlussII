<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f59a16c58274 -->

# Shelf::upper

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::upper() const
```

## What It Does

Uppercases every character in a `Note` (string) shelf's cells — the mirror image
of [`lower()`](lower.md). Common uses include normalizing free-typed codes or
abbreviations before comparing or grouping by them. Requires the shelf to be
`Note`-kind.

```{note} ASCII vs. Unicode case mapping
Exactly the same caveat as [`lower()`](lower.md): ASCII `a`-`z` mapping is always
available; correct handling of accented or non-Latin uppercase mapping depends on
whether this build links the optional Unicode backend.
```

- A null cell on input stays null on output.
- For the opposite transform, see [`lower()`](lower.md).

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, with every character
    uppercased; non-alphabetic characters are left exactly as they were.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Uppercase a text shelf.

<!-- example: table/reference/shelf/upper_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}));
  auto out = codes.upper();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  GH-001
1  GH-002
2  GH-003
ptype: Note
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/upper_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.upper();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::upper: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/upper_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"gh-001", "Gh-002", "GH-003"}));
  Shelf bad;
  try {
    auto out = bad.upper();
  } catch (const pluss::Error& e) {
    std::cout << "upper: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
upper: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::lower`](lower.md): the inverse transform.
- [`Shelf::casefold`](casefold.md): case folding intended for comparison rather
  than display.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unname.html">
    <span class="label">Previous</span>
    <span class="title">unname</span>
  </a>
  <a class="next-link" href="value.html">
    <span class="label">Next</span>
    <span class="title">value</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f49c0da03656 -->

# Shelf::lower

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::lower() const
```

## What It Does

Lowercases every character in a `Note` (string) shelf's cells — the classic
normalization step before a case-insensitive comparison, a grouping key that
shouldn't be split by casing accidents, or a lookup against a canonical lowercase
reference list. Requires the shelf to be `Note`-kind.

```{note} ASCII vs. Unicode case mapping
On plain ASCII text, `lower()` behaves exactly as you'd expect: `A`-`Z` becomes
`a`-`z`, everything else is untouched. Non-ASCII case mapping depends on whether this
build links the optional Unicode backend (GNU libunistring).
```

- A null cell on input stays null on output.
- For the opposite transform, see [`upper()`](upper.md). For a comparison-oriented
  case normalization, see [`casefold()`](casefold.md).

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, with every character
    lowercased; non-alphabetic characters (digits, punctuation, whitespace) are left
    exactly as they were.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lowercase a text shelf.

<!-- example: table/reference/shelf/lower_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  auto out = cities.lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  accra
1  tema
2  kumasi
ptype: Note
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/lower_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.lower();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::lower: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/lower_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  Shelf bad;
  try {
    auto out = bad.lower();
  } catch (const pluss::Error& e) {
    std::cout << "lower: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lower: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::upper`](upper.md): the inverse transform.
- [`Shelf::casefold`](casefold.md): case folding intended for comparison rather
  than display.
- [`Shelf::titlecase`](titlecase.md): capitalize the first letter of each word
  instead of lowercasing everything.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lor.html">
    <span class="label">Previous</span>
    <span class="title">lor</span>
  </a>
  <a class="next-link" href="lstrip.html">
    <span class="label">Next</span>
    <span class="title">lstrip</span>
  </a>
</div>


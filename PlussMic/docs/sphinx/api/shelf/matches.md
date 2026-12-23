<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6089f447b0a9 -->

# Shelf::matches

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::matches(std::string_view pattern) const
```

## What It Does

Checks each cell of a `Note` (string) shelf against a regular expression, replacing
each cell with a `Bool`. `matches()` is a **start-anchored search**, not a full-string
match: it reports `true` as soon as `pattern` matches a *prefix* of the cell's text
— anything left over after the match doesn't matter. For a check that requires the
pattern to consume the entire string, see [`fullmatch()`](fullmatch.md). Requires the
shelf to be `Note`-kind.

- An invalid regex pattern throws at call time (from the internal pattern
  compilation), independent of the shelf's contents.
- Changes the shelf's payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.

## Parameters

**pattern** (`std::string_view`)

A regular expression (ECMAScript-flavored, via `std::regex`). Internally,
`matches()` wraps it as `^(?:pattern)` before searching.

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as `*this`, holding the
    elementwise match result.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A pattern matching only part of the string still counts as `true`.

<!-- example: table/reference/shelf/matches_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "SKU-42", "SKU-4"}));
  auto out = codes.matches("SKU-[0-9]{2}");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/matches_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.matches("1");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::matches: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/matches_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "SKU-42", "SKU-4"}));
  Shelf bad;
  try {
    auto out = bad.matches("SKU-[0-9]{2}");
  } catch (const pluss::Error& e) {
    std::cout << "matches: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matches: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::fullmatch`](fullmatch.md): the whole-string-must-match counterpart.
- [`Shelf::extract`](extract.md): pull out capture groups instead of just a
  boolean result.
- [`Shelf::starts`](starts.md): a literal (non-regex) prefix check.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="matmul.html">
    <span class="label">Next</span>
    <span class="title">matmul</span>
  </a>
</div>


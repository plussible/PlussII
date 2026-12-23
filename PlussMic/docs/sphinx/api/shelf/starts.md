<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9702e3e25555 -->

# Shelf::starts

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::starts(std::string_view prefix) const
```

## What It Does

Checks a `Note` (string) shelf's cells for a literal, case-sensitive prefix match,
replacing each cell with a `Bool` — `true` where the cell's text begins with
`prefix`, `false` where it doesn't. The payload kind changes from `Note` to `Series`
(`Bool`). Requires the shelf to be `Note`-kind.

`starts()` has exactly one overload and takes no options — always a plain,
case-sensitive, literal check. There's no regex mode; use [`matches()`](matches.md)
with a pattern anchored at the start for anything more flexible.

- Case-sensitive, literal comparison only — no regex mode, no case-insensitivity
  toggle. Normalize with [`lower()`](lower.md)/[`casefold()`](casefold.md) first, or
  use [`matches()`](matches.md), for anything more flexible.
- Changes the shelf's payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.

## Parameters

**prefix** (`std::string_view`)

The literal text to check for at the start of each cell. An empty prefix matches
every non-null cell.

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as `*this`, holding the
    elementwise prefix check.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check a text shelf for a literal prefix.

<!-- example: table/reference/shelf/starts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "sku-1002", "REF-2003"}));
  auto out = codes.starts("SKU-");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/starts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.starts("1");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::starts: expected Note payload
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/starts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "sku-1002", "REF-2003"}));
  Shelf bad;
  try {
    auto out = bad.starts("SKU-");
  } catch (const pluss::Error& e) {
    std::cout << "starts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
starts: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ends`](ends.md): the same check anchored at the end instead of the
  start.
- [`Shelf::matches`](matches.md): a regex-anchored-at-start check, for patterns
  more flexible than a literal prefix.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="split.html">
    <span class="label">Previous</span>
    <span class="title">split</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>


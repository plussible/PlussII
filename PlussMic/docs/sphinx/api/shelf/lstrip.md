<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5d942f22f83 -->

# Shelf::lstrip

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::lstrip() const
Shelf Shelf::lstrip(std::string_view chars) const
```

## What It Does

The left-only half of [`strip()`](strip.md): trims characters from the **start** of
a `Note` shelf's cells, leaving the trailing end untouched. Same two policies as
`strip()` (whitespace by default, character-set membership with `chars`) — see that
page for the full explanation of why the `chars` overload is set-membership, not
literal substring matching.

- See [`strip()`](strip.md) for the full explanation of the default-whitespace vs.
  `chars`-set-membership policies, and the non-`Note` throw
  (`"Shelf::lstrip is only valid for Note payload"` /
  `"Shelf::lstrip(chars) is only valid for Note payload"`).

## Parameters

**chars** (`std::string_view`, `chars`-overload only)

The set of characters to strip from each cell's left edge only.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, with each cell's leading text
    trimmed.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Strip a leading marker character, leaving the trailing end untouched.

<!-- example: table/reference/shelf/lstrip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ids = Shelf(pluss::make_note({"#203930", "##7788", "4455##"}));
  auto out = ids.lstrip("#");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  203930
1  7788
2  4455##
ptype: Note
```
<!-- /example -->

### Example 2

Only leading whitespace is removed.

<!-- example: table/reference/shelf/lstrip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"  Accra ", "Tema  ", " Kumasi"}));
  std::cout << t << "\n";
  std::cout << t.lstrip() << "\n";
  return 0;
}
```

Output

```text
0    Accra 
1  Tema  
2   Kumasi
ptype: Note

0  Accra 
1  Tema  
2  Kumasi
ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/lstrip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"  Accra ", "Tema  ", " Kumasi"}));
  Shelf bad;
  try {
    std::cout << bad.lstrip() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lstrip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lstrip: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::rstrip`](rstrip.md): the mirror image, trimming the trailing end only.
- [`Shelf::strip`](strip.md): both ends at once.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lower.html">
    <span class="label">Previous</span>
    <span class="title">lower</span>
  </a>
  <a class="next-link" href="lt.html">
    <span class="label">Next</span>
    <span class="title">lt</span>
  </a>
</div>


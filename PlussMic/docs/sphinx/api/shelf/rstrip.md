<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5c7f7e951cee -->

# Shelf::rstrip

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rstrip() const
Shelf Shelf::rstrip(std::string_view chars) const
```

## What It Does

The right-only half of [`strip()`](strip.md): trims characters from the **end** of
a `Note` shelf's cells, leaving the leading edge untouched. Same two policies as
`strip()` (whitespace by default, character-set membership with `chars`).

- See [`strip()`](strip.md) for the full explanation of the default-whitespace vs.
  `chars`-set-membership policies, and the non-`Note` throw.

## Parameters

**chars** (`std::string_view`, `chars`-overload only)

The set of characters to strip from each cell's right edge only.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, with each cell's trailing
    text trimmed.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Strip a trailing marker character, leaving the leading end untouched.

<!-- example: table/reference/shelf/rstrip_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ids = Shelf(pluss::make_note({"#203930", "##7788", "4455##"}));
  auto out = ids.rstrip("#");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  #203930
1  ##7788
2  4455
ptype: Note
```
<!-- /example -->

### Example 2

Only trailing whitespace is removed.

<!-- example: table/reference/shelf/rstrip_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"  Accra ", "Tema  ", " Kumasi"}));
  std::cout << t << "\n";
  std::cout << t.rstrip() << "\n";
  return 0;
}
```

Output

```text
0    Accra 
1  Tema  
2   Kumasi
ptype: Note

0    Accra
1  Tema
2   Kumasi
ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rstrip_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"  Accra ", "Tema  ", " Kumasi"}));
  Shelf bad;
  try {
    std::cout << bad.rstrip() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rstrip: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rstrip: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::lstrip`](lstrip.md): the mirror image, trimming the leading end only.
- [`Shelf::strip`](strip.md): both ends at once.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rpow.html">
    <span class="label">Previous</span>
    <span class="title">rpow</span>
  </a>
  <a class="next-link" href="rsub.html">
    <span class="label">Next</span>
    <span class="title">rsub</span>
  </a>
</div>


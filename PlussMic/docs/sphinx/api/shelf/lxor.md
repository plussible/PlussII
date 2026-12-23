<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2b4c72f65d62 -->

# Shelf::lxor

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::lxor(const Shelf& other) const
```

## What It Does

Elementwise logical XOR, following [`land()`](land.md)'s shared mechanics: single
overload, `Bool`-only requirement, positional matching, and display labels carried
from `*this`. Unlike AND/OR, XOR reports `true` exactly where the two operands
**disagree**.

- See [`land()`](land.md) for the family-wide mechanics.
- See [`rxor()`](rxor.md) for how its reflected form's display-label behavior
  differs, the same way [`rand()`](rand.md) differs from `land()`.

## Parameters

**other** (`const Shelf&`)

A `Bool`-typed `Series` shelf, the same length as `*this`.

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    logical XOR.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

XOR two boolean shelves.

<!-- example: table/reference/shelf/lxor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool));
  auto right = Shelf(pluss::make_series({true, true, false}, pluss::ScalarType::Bool));

  auto out = left.lxor(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
ptype: Series
```
<!-- /example -->

### Example 2

The same call with the operands swapped in role (`a` and `b` exchange places).

<!-- example: table/reference/shelf/lxor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  std::cout << a.lxor(b) << "\n";
  std::cout << b.lxor(a) << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  false
ptype: Series

0  false
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/lxor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  Shelf bad;
  try {
    std::cout << bad.lxor(b) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lxor: Shelf::lxor(Shelf): operand is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rxor`](rxor.md): the reflected form.
- [`Shelf::land`](land.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lt.html">
    <span class="label">Previous</span>
    <span class="title">lt</span>
  </a>
  <a class="next-link" href="map.html">
    <span class="label">Next</span>
    <span class="title">map</span>
  </a>
</div>


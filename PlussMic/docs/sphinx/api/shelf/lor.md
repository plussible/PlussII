<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 38040ec083f3 -->

# Shelf::lor

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::lor(const Shelf& other) const
```

## What It Does

Elementwise logical OR, following [`land()`](land.md)'s shared mechanics: single
overload, `Bool`-only requirement, positional matching, and display labels carried
from `*this`.

- See [`land()`](land.md) for the family-wide mechanics: the `Bool`-only
  requirement, positional matching, and the length-mismatch/non-`Bool` throws.
- See [`ror()`](ror.md) for how its reflected form's display-label behavior differs
  from `lor()`, the same way [`rand()`](rand.md) differs from `land()`.

## Parameters

**other** (`const Shelf&`)

A `Bool`-typed `Series` shelf, the same length as `*this`.

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    logical OR.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

OR two boolean shelves.

<!-- example: table/reference/shelf/lor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, false}, pluss::ScalarType::Bool));
  auto right = Shelf(pluss::make_series({false, false, true}, pluss::ScalarType::Bool));

  auto out = left.lor(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 2

The same call with the operands swapped in role (`a` and `b` exchange places).

<!-- example: table/reference/shelf/lor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  std::cout << a.lor(b) << "\n";
  std::cout << b.lor(a) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
ptype: Series

0  true
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/lor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  Shelf bad;
  try {
    std::cout << bad.lor(b) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lor: Shelf::lor(Shelf): operand is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::ror`](ror.md): the reflected form.
- [`Shelf::land`](land.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log2.html">
    <span class="label">Previous</span>
    <span class="title">log2</span>
  </a>
  <a class="next-link" href="lower.html">
    <span class="label">Next</span>
    <span class="title">lower</span>
  </a>
</div>


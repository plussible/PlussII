<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1c1986aecb57 -->

# Shelf::ne

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::ne(double other) const
Shelf Shelf::ne(std::string_view other) const
Shelf Shelf::ne(const char* other) const
Shelf Shelf::ne(const Shelf& other) const
```

## What It Does

The complement of [`eq()`](eq.md) — `ne()` reports `true` at every position where
`eq()` would report `false`, and vice versa. Same overload shape, same positional
matching, same stringify-then-compare behavior on the string overload for non-`Note`
shelves.

- See [`eq()`](eq.md) for the family-wide mechanics: positional matching, the
  length-mismatch throw, and the string-overload's stringify-then-compare behavior
  on non-`Note` shelves.

## Parameters

**other** (`double`, `std::string_view`, or `const Shelf&`)

Same shape as [`eq()`](eq.md).

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    inequality result — exactly the logical negation of what `eq()` would return for
    the same arguments.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare every value against a scalar.

<!-- example: table/reference/shelf/ne_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto out = scores.ne(85.0);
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

Compare two shelves positionally.

<!-- example: table/reference/shelf/ne_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto targets = Shelf(pluss::make_series({72.0, 80.0, 95.0}));
  auto out_pair = scores.ne(targets);
  std::cout << out_pair; std::cout << "\n";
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

### Example 3

String inequality on a `Note` shelf.

<!-- example: table/reference/shelf/ne_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  auto out_names = names.ne("Bola");
  std::cout << out_names; std::cout << "\n";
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

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/ne_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.ne(1.0);
    std::cout << "ne: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::ne(double): operation requires a Series-backed Shelf
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/ne_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  Shelf bad;
  try {
    auto out_names = bad.ne("Bola");
  } catch (const pluss::Error& e) {
    std::cout << "ne: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ne: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::eq`](eq.md): the complementary equality check, and the canonical
  reference for this family's shared mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ndistinct.html">
    <span class="label">Previous</span>
    <span class="title">ndistinct</span>
  </a>
  <a class="next-link" href="nnan.html">
    <span class="label">Next</span>
    <span class="title">nnan</span>
  </a>
</div>


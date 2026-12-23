<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3c3cc804c4ed -->

# Shelf::gt

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::gt(double other) const
Shelf Shelf::gt(std::string_view other) const
Shelf Shelf::gt(const char* other) const
Shelf Shelf::gt(const Shelf& other) const
```

## What It Does

Elementwise "greater than", the mirror image of [`lt()`](lt.md), following
[`eq()`](eq.md)'s shared overload shape and positional matching. Like `lt()`, the
string overload stringifies numeric values before comparing lexicographically — see
[`lt()`](lt.md) for a concrete example of why that can disagree with numeric
ordering.

- See [`eq()`](eq.md) for the family-wide mechanics.
- `gt(x)` is always the exact logical negation of `le(x)` for the same argument —
  there is no `NULL`-handling subtlety that would break that relationship here.

## Parameters

**other** (`double`, `std::string_view`, or `const Shelf&`)

Same shape as [`eq()`](eq.md).

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    "greater than" result.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare every value against a scalar.

<!-- example: table/reference/shelf/gt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto out = scores.gt(85.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 2

Compare two shelves positionally.

<!-- example: table/reference/shelf/gt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto targets = Shelf(pluss::make_series({72.0, 80.0, 95.0}));
  auto out_pair = scores.gt(targets);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 3

String comparison on a `Note` shelf.

<!-- example: table/reference/shelf/gt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  auto out_names = names.gt("Bola");
  std::cout << out_names; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/gt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.gt(1.0);
    std::cout << "gt: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::gt(double): operation requires a Series-backed Shelf
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/gt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  Shelf bad;
  try {
    auto out_names = bad.gt("Bola");
  } catch (const pluss::Error& e) {
    std::cout << "gt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
gt: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ge`](ge.md): the inclusive form.
- [`Shelf::lt`](lt.md): the opposite direction, including the lexicographic gotcha
  that also applies to `gt()`'s string overload.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="group.html">
    <span class="label">Previous</span>
    <span class="title">group</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>


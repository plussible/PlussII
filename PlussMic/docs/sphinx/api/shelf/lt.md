<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9985d67645bb -->

# Shelf::lt

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::lt(double other) const
Shelf Shelf::lt(std::string_view other) const
Shelf Shelf::lt(const char* other) const
Shelf Shelf::lt(const Shelf& other) const
```

## What It Does

Elementwise "less than", following [`eq()`](eq.md)'s shared overload shape and
positional matching. Unlike a `strict` toggle you might expect from
[`DataFrame::lt`](../dataframe/lt.md), `Shelf::lt()` has no `bool strict` parameter
at all — it's always strict (use [`le()`](le.md) for the inclusive form).

```{important} The string overload compares text, not numbers
On a numeric shelf, `lt(std::string_view)` stringifies each value and does a plain
lexicographic string comparison against `other` — it does **not** parse `other` as a
number. This can disagree sharply with numeric ordering: `"10"` sorts *before* `"9"`
lexicographically (`'1' < '9'` as the first character), even though `10 > 9`
numerically. Example 3 below shows this concretely.
```

- See [`eq()`](eq.md) for the family-wide mechanics: positional matching and the
  length-mismatch throw (`"Shelf::lt(Shelf): positional comparison requires
  identical lengths"`).
- There is no `strict`/inclusive toggle on `Shelf`'s comparison family the way
  [`DataFrame::lt`](../dataframe/lt.md) has — `lt()` is always strict;
  [`le()`](le.md) is the separate, independently-implemented inclusive form.

## Parameters

**other** (`double`, `std::string_view`, or `const Shelf&`)

Same shape as [`eq()`](eq.md).

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    "less than" result.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare every value against a scalar.

<!-- example: table/reference/shelf/lt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto out = scores.lt(85.0);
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

Compare two shelves positionally.

<!-- example: table/reference/shelf/lt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto targets = Shelf(pluss::make_series({72.0, 80.0, 95.0}));
  auto out_pair = scores.lt(targets);
  std::cout << out_pair; std::cout << "\n";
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

### Example 3

The string-overload lexicographic gotcha on a numeric shelf.

<!-- example: table/reference/shelf/lt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 10.0, 21.0}));

  auto lexicographic = values.lt("9");
  auto numeric = values.lt(9.0);
  std::cout << lexicographic << "\n" << numeric;
  return 0;
}
```

Output

```text
0  true
1  true
2  true
ptype: Series

0  true
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/lt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.lt(1.0);
    std::cout << "lt: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::lt(double): operation requires a Series-backed Shelf
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/lt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  Shelf bad;
  try {
    auto out = bad.lt(85.0);
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lt: Shelf::lt(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::le`](le.md): the inclusive ("less than or equal") form.
- [`Shelf::gt`](gt.md): the opposite direction.
- [`Shelf::eq`](eq.md): the canonical reference for this family's shared mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lstrip.html">
    <span class="label">Previous</span>
    <span class="title">lstrip</span>
  </a>
  <a class="next-link" href="lxor.html">
    <span class="label">Next</span>
    <span class="title">lxor</span>
  </a>
</div>


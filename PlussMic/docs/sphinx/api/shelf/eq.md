<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 221bb59cbbce -->

# Shelf::eq

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::eq(double other) const
Shelf Shelf::eq(std::string_view other) const
Shelf Shelf::eq(const char* other) const
Shelf Shelf::eq(const Shelf& other) const
```

## What It Does

Elementwise equality, returning a `Bool`-typed `Series` shelf. The `double`
overload compares every value against the same scalar; the `Shelf` overload
compares two shelves **positionally** (same length required, no case-label
alignment); the `std::string_view` overload (with a `const char*` convenience
wrapper that just forwards to it) behaves differently depending on the calling
shelf's kind:

- On a `Note` (string) shelf, it compares each string directly against `other`.
- On any other kind (a numeric `Series` shelf, for example), it **stringifies**
  each value first, then does a plain string comparison against `other`. It does not
  parse `other` as a number and compare numerically.

```{important} eq() is the canonical comparison-family reference
`ne`, `lt`, `le`, `gt`, and `ge` all share this exact overload shape and
positional-matching rule. Their own pages focus on what's different about each
operator; this page covers the shared mechanics once. See [`lt()`](lt.md)
specifically for why the string-overload's stringify-then-compare behavior matters
more for ordering operators than it does for equality.
```

- The comparison family also accepts `Timeline`/`TimeIndex`-kind shelves on the
  `Shelf` overload (comparing timestamps), and `Note`-vs-`Note` on the same
  overload (comparing strings) — this page focuses on the numeric case, which is
  the most common.
- Mixing incompatible payload kinds on the `Shelf` overload (for example, a numeric
  shelf against a `Note` shelf) throws `"unsupported payload combination"`.
- Every method in this family reports its own name in error messages
  (`Shelf::eq(Shelf)`, `Shelf::lt(Shelf)`, and so on), not a shared generic one.

## Parameters

**other** (`double`, `std::string_view`, or `const Shelf&`)

The value to compare against. For the `Shelf` overload, must be the same length as
`*this`.

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    equality result.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare every value against a scalar.

<!-- example: table/reference/shelf/eq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto out = scores.eq(85.0);
  std::cout << out; std::cout << "\n";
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

### Example 2

Compare two shelves positionally.

<!-- example: table/reference/shelf/eq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto targets = Shelf(pluss::make_series({72.0, 80.0, 95.0}));
  auto out_pair = scores.eq(targets);
  std::cout << out_pair; std::cout << "\n";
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

### Example 3

String equality on a `Note` shelf compares text directly.

<!-- example: table/reference/shelf/eq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  auto out_names = names.eq("Bola");
  std::cout << out_names; std::cout << "\n";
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

### Example 4

String equality on a numeric shelf stringifies first.

<!-- example: table/reference/shelf/eq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({9.0, 10.0, 11.0}));
  auto out_values = values.eq("10");
  std::cout << out_values; std::cout << "\n";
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

### Example 5

A length mismatch throws rather than aligning or padding.

<!-- example: table/reference/shelf/eq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto too_short = Shelf(pluss::make_series({1.0, 2.0}));
  try {
    auto bad = scores.eq(too_short);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::eq(Shelf): positional comparison requires identical lengths
```
<!-- /example -->

### Example 6

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/eq_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.eq(1.0);
    std::cout << "eq: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::eq(double): operation requires a Series-backed Shelf
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/eq_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({9.0, 10.0, 11.0}));
  Shelf bad;
  try {
    auto out_values = bad.eq("10");
  } catch (const pluss::Error& e) {
    std::cout << "eq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
eq: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ne`](ne.md): the complementary inequality check.
- [`Shelf::lt`](lt.md), [`Shelf::le`](le.md), [`Shelf::gt`](gt.md),
  [`Shelf::ge`](ge.md): the ordering operators, sharing this overload shape but with
  a real gotcha in the string overload.
- [`DataFrame::eq`](../dataframe/eq.md): the multi-feature counterpart.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ends.html">
    <span class="label">Previous</span>
    <span class="title">ends</span>
  </a>
  <a class="next-link" href="exp.html">
    <span class="label">Next</span>
    <span class="title">exp</span>
  </a>
</div>


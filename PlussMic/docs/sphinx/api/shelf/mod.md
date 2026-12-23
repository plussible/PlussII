<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2cf88cdd8d75 -->

# Shelf::mod

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::mod(double other) const
Shelf Shelf::mod(const Shelf& other) const
```

## What It Does

Elementwise remainder — the complement to [`floordiv()`](floordiv.md): for each
position, `divisor * floordiv_result + mod_result` reconstructs the original
dividend. Follows [`add()`](add.md)'s shared mechanics (positional matching,
length-mismatch throw, no `Note`-payload support).

```{important} Negative operands are deliberately not covered
`mod()` delegates to the underlying `Series` library's own `remainder()` primitive,
which is not implemented in this repository — its exact sign convention for negative
dividends or divisors can't be verified here. Every example on this page uses
positive operands only, where the convention is unambiguous.
```

- See [`add()`](add.md) for the family-wide mechanics: positional matching and the
  length-mismatch throw.
- See [`floordiv()`](floordiv.md) for the complementary quotient — the two methods
  are computed independently (not derived from each other), but always satisfy
  `divisor * floordiv_result + mod_result == dividend` for the positive operands
  shown here.

## Parameters

**other** (`double` or `const Shelf&`)

The divisor(s). For the `Shelf` overload, must be the same length as `*this`.

## Returns

`Shelf`
    A new shelf, same length as `*this`, holding the elementwise remainder.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Remainder against a scalar divisor.

<!-- example: table/reference/shelf/mod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto out = amounts.mod(5.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2
1  1
2  3
ptype: Series
```
<!-- /example -->

### Example 2

Remainder against another shelf, positionally.

<!-- example: table/reference/shelf/mod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto divisors = Shelf(pluss::make_series({4.0, 7.0, 9.0}));
  auto out_pair = amounts.mod(divisors);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  5
2  6
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/mod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.mod(1.0);
    std::cout << "mod: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::mod(double): unsupported payload for operator '%' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/mod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  Shelf bad;
  try {
    auto out = bad.mod(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "mod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mod: Shelf::mod(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rmod`](rmod.md): the reflected form.
- [`Shelf::floordiv`](floordiv.md): the complementary floored quotient.
- [`Shelf::add`](add.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min.html">
    <span class="label">Previous</span>
    <span class="title">min</span>
  </a>
  <a class="next-link" href="mode.html">
    <span class="label">Next</span>
    <span class="title">mode</span>
  </a>
</div>


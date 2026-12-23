<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eb863739eb5a -->

# Shelf::floordiv

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::floordiv(double other) const
Shelf Shelf::floordiv(const Shelf& other) const
```

## What It Does

Floor division: computes `floor((*this) / other)`, elementwise — always the
mathematical floor of the true (floating-point) quotient, not a truncation toward
zero. Follows [`add()`](add.md)'s shared mechanics (positional matching,
length-mismatch throw, no `Note`-payload support).

```{important} Floor, not truncation
`floordiv()` is defined as `floor(true_divide(a, b))`. For positive operands this
matches ordinary integer division; the distinction only shows up with negative
operands, which this reference deliberately avoids — the exact rounding convention
for negative divisors depends on the underlying `Series` library and isn't asserted
here.
```

- See [`add()`](add.md) for the family-wide mechanics: positional matching and the
  length-mismatch throw.
- See [`mod()`](mod.md) for the complementary remainder: for each position,
  `divisor * floordiv_result + mod_result` reconstructs the original dividend.
- Internally computed as `floor(true_divide(a, b))`, always promoting to
  floating point first — the same underlying `true_divide()` primitive
  [`truediv()`](truediv.md) uses.

## Parameters

**other** (`double` or `const Shelf&`)

The divisor(s). For the `Shelf` overload, must be the same length as `*this`.

## Returns

`Shelf`
    A new shelf, same length as `*this`, holding the elementwise floored quotient.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide every value by a scalar and floor the result.

<!-- example: table/reference/shelf/floordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto out = amounts.floordiv(5.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  3
1  5
2  6
ptype: Series
```
<!-- /example -->

### Example 2

Floor-divide two shelves positionally.

<!-- example: table/reference/shelf/floordiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto divisors = Shelf(pluss::make_series({4.0, 7.0, 9.0}));
  auto out_pair = amounts.floordiv(divisors);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  4
1  3
2  3
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/floordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.floordiv(1.0);
    std::cout << "floordiv: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::floordiv(double): unsupported payload for operator '//' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/floordiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  Shelf bad;
  try {
    auto out = bad.floordiv(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "floordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floordiv: Shelf::floordiv(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rfloordiv`](rfloordiv.md): the reflected form.
- [`Shelf::mod`](mod.md): the complementary remainder operator.
- [`Shelf::truediv`](truediv.md): the unfloored quotient this method floors.
- [`Shelf::add`](add.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="flow.html">
    <span class="label">Next</span>
    <span class="title">flow</span>
  </a>
</div>


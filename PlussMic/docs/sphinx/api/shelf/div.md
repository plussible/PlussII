<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ac94c2fa61d3 -->

# Shelf::div

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::div(double other) const
Shelf Shelf::div(const Shelf& other) const
```

## What It Does

Elementwise division, following [`add()`](add.md)'s shared mechanics (positional
matching, length-mismatch throw, no `Note`-payload support). `div()` delegates to the
underlying `Series` library's own `div()` algebra, which is a distinct code path from
[`truediv()`](truediv.md) (which always promotes to floating point via
`true_divide()`). For the `Float64`-typed shelves used throughout this reference, the
two produce identical results; the distinction can matter for integer-typed shelves,
where `div()`'s exact type-preservation behavior comes from outside this repository
and isn't asserted here — prefer [`truediv()`](truediv.md) when you specifically want
guaranteed floating-point division regardless of input type.

- See [`add()`](add.md) for the family-wide mechanics: positional matching and the
  length-mismatch throw (`"Shelf::div(Shelf): positional operation requires
  identical lengths"`).
- `div()` has no `Note`-payload special case, unlike `add()`/`mul()`.
- For `Float64` data, `div()` and [`truediv()`](truediv.md) always agree — reach for
  `truediv()` when the underlying type might not be floating-point and you need
  float division guaranteed.

## Parameters

**other** (`double` or `const Shelf&`)

The divisor(s). For the `Shelf` overload, must be the same length as `*this`.

## Returns

`Shelf`
    A new shelf, same length as `*this`, holding the elementwise quotient.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide every value by a scalar.

<!-- example: table/reference/shelf/div_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.div(4.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2.5
1  5
2  7.5
ptype: Series
```
<!-- /example -->

### Example 2

Divide two shelves positionally.

<!-- example: table/reference/shelf/div_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto splits = Shelf(pluss::make_series({4.0, 8.0, 9.0}));
  auto out_pair = prices.div(splits);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2.5
1  2.5
2  3.333333333
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/div_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.div(1.0);
    std::cout << "div: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::div(double): unsupported payload for operator '/' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/div_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.div(4.0);
  } catch (const pluss::Error& e) {
    std::cout << "div: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
div: Shelf::div(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::truediv`](truediv.md): the always-floating-point counterpart.
- [`Shelf::rdiv`](rdiv.md): the reflected form.
- [`Shelf::floordiv`](floordiv.md), [`Shelf::mod`](mod.md): related division-family
  operators with their own rounding behavior.
- [`Shelf::add`](add.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="distinct.html">
    <span class="label">Previous</span>
    <span class="title">distinct</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>


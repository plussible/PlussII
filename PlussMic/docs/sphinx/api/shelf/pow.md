<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1e21016a4fbb -->

# Shelf::pow

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::pow(double other) const
Shelf Shelf::pow(const Shelf& other) const
```

## What It Does

Elementwise exponentiation, computed via `std::pow` after promoting both operands to
`Float64`. Follows [`add()`](add.md)'s shared mechanics (positional matching,
length-mismatch throw, no `Note`-payload support). This reference sticks to positive
bases and small exponents throughout — `std::pow`'s behavior for negative bases with
fractional exponents (which can produce `NaN`) isn't exercised here.

- See [`add()`](add.md) for the family-wide mechanics: positional matching and the
  length-mismatch throw (here, `"Shelf::pow: operand length mismatch"` for the
  `Shelf` overload's internal check, distinct from the generic
  `"positional operation requires identical lengths"` message the rest of the family
  uses).
- No `Note`-payload special case — `pow()` requires numeric shelves only.

## Parameters

**other** (`double` or `const Shelf&`)

The exponent(s). For the `Shelf` overload, must be the same length as `*this`.

## Returns

`Shelf`
    A new `Float64` shelf, same length as `*this`, holding the elementwise power.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Raise every value to the same scalar power.

<!-- example: table/reference/shelf/pow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = base.pow(3.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  8
1  27
2  64
ptype: Series
```
<!-- /example -->

### Example 2

Raise each value to its own exponent, positionally.

<!-- example: table/reference/shelf/pow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto exps = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out_pair = base.pow(exps);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2
1  9
2  64
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/pow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.pow(1.0);
    std::cout << "pow: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::pow(double): unsupported payload for operator '**' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/pow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  Shelf bad;
  try {
    auto out = bad.pow(3.0);
  } catch (const pluss::Error& e) {
    std::cout << "pow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pow: Shelf::pow(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rpow`](rpow.md): the reflected form.
- [`Shelf::add`](add.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plot.html">
    <span class="label">Previous</span>
    <span class="title">plot</span>
  </a>
  <a class="next-link" href="prod.html">
    <span class="label">Next</span>
    <span class="title">prod</span>
  </a>
</div>


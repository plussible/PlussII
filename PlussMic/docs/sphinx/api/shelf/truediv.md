<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c3e9b8c79730 -->

# Shelf::truediv

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::truediv(double other) const
Shelf Shelf::truediv(const Shelf& other) const
```

## What It Does

Elementwise division that always promotes to floating point first — internally,
both operands are converted to `Float64` and divided via the library's
`true_divide()` primitive, regardless of what numeric type the source shelf holds.
This is a stricter guarantee than [`div()`](div.md), which delegates to the raw
`Series::div()` algebra and may not promote integer types the same way. For the
`Float64`-typed examples used throughout this reference, `truediv()` and `div()`
produce identical results.

- See [`add()`](add.md) for the family-wide mechanics: positional matching and the
  length-mismatch throw.
- Prefer `truediv()` over [`div()`](div.md) when you want a guaranteed
  floating-point result regardless of the source shelf's underlying numeric type.

## Parameters

**other** (`double` or `const Shelf&`)

The divisor(s). For the `Shelf` overload, must be the same length as `*this`.

## Returns

`Shelf`
    A new `Float64` shelf, same length as `*this`, holding the elementwise quotient.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide every value by a scalar.

<!-- example: table/reference/shelf/truediv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.truediv(4.0);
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

<!-- example: table/reference/shelf/truediv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto splits = Shelf(pluss::make_series({4.0, 8.0, 9.0}));
  auto out_pair = prices.truediv(splits);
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

<!-- example: table/reference/shelf/truediv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.truediv(1.0);
    std::cout << "truediv: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::truediv(double): unsupported payload for operator '/' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/truediv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.truediv(4.0);
  } catch (const pluss::Error& e) {
    std::cout << "truediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
truediv: Shelf::truediv(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::div`](div.md): the more permissive counterpart, delegating to the raw
  `Series::div()` algebra instead of always promoting to float.
- [`Shelf::rtruediv`](rtruediv.md): the reflected form.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transform.html">
    <span class="label">Previous</span>
    <span class="title">transform</span>
  </a>
  <a class="next-link" href="trunc.html">
    <span class="label">Next</span>
    <span class="title">trunc</span>
  </a>
</div>


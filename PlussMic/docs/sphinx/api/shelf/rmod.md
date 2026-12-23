<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2e4a3d313d5e -->

# Shelf::rmod

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rmod(double other) const
Shelf Shelf::rmod(const Shelf& other) const
```

## What It Does

The reflected form of [`mod()`](mod.md) — computes `other % (*this)` instead of
`(*this) % other`. Same positive-operands-only caveat as `mod()` applies: the
underlying remainder algorithm's negative-operand convention isn't verified in this
repository.

- `amounts.rmod(x)` always equals `x % amounts` — the mirror image of
  [`mod()`](mod.md).
- If the scalar or `other` value at a position is smaller than the corresponding
  value in `*this`, the remainder is just that smaller value itself (dividing `0`
  whole times) — for example, `amounts.rmod(5.0)` would give `5, 5, 5` here, since
  `5` is smaller than every value in `amounts`.

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`mod()`](mod.md).

## Returns

`Shelf`
    A new shelf holding `other % (*this)`, elementwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Remainder of a scalar against every value.

<!-- example: table/reference/shelf/rmod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto out = amounts.rmod(200.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  13
1  18
2  2
ptype: Series
```
<!-- /example -->

### Example 2

Reflected against another shelf.

<!-- example: table/reference/shelf/rmod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto multiples = Shelf(pluss::make_series({50.0, 80.0, 90.0}));
  auto out_pair = amounts.rmod(multiples);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  16
1  2
2  24
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rmod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  Shelf bad;
  try {
    auto out = bad.rmod(200.0);
  } catch (const pluss::Error& e) {
    std::cout << "rmod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rmod: Shelf::rmod(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::mod`](mod.md): the forward form.
- [`Shelf::rfloordiv`](rfloordiv.md): the complementary reflected quotient.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rfloordiv.html">
    <span class="label">Previous</span>
    <span class="title">rfloordiv</span>
  </a>
  <a class="next-link" href="rmul.html">
    <span class="label">Next</span>
    <span class="title">rmul</span>
  </a>
</div>


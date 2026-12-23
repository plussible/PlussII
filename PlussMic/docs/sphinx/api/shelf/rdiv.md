<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d4913c7348d5 -->

# Shelf::rdiv

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rdiv(double other) const
Shelf Shelf::rdiv(const Shelf& other) const
```

## What It Does

The reflected form of [`div()`](div.md). Division is not commutative, so `rdiv()`
computes `other / (*this)` instead of `(*this) / other`.

- `prices.rdiv(x)` always equals `x / prices` — the mirror image of
  [`div()`](div.md), not a synonym for it.
- See [`add()`](add.md) for the family-wide shared mechanics.

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`div()`](div.md).

## Returns

`Shelf`
    A new shelf holding `other / (*this)`, elementwise.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide a scalar by every value.

<!-- example: table/reference/shelf/rdiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.rdiv(4.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0.4
1  0.2
2  0.1333333333
ptype: Series
```
<!-- /example -->

### Example 2

Reflected against another shelf.

<!-- example: table/reference/shelf/rdiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto splits = Shelf(pluss::make_series({4.0, 8.0, 9.0}));
  auto out_pair = prices.rdiv(splits);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0.4
1  0.4
2  0.3
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/rdiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.rdiv(1.0);
    std::cout << "rdiv: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::rdiv(double): unsupported payload for operator '/' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rdiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.rdiv(4.0);
  } catch (const pluss::Error& e) {
    std::cout << "rdiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rdiv: Shelf::rdiv(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::div`](div.md): the forward form.
- [`Shelf::rtruediv`](rtruediv.md): the always-floating-point reflected counterpart.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rank.html">
    <span class="label">Previous</span>
    <span class="title">rank</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5b068441bab -->

# Shelf::rtruediv

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rtruediv(double other) const
Shelf Shelf::rtruediv(const Shelf& other) const
```

## What It Does

The reflected form of [`truediv()`](truediv.md) — computes `other / (*this)` with
both operands promoted to floating point first, the same guarantee `truediv()`
makes in the forward direction.

- See [`rdiv()`](rdiv.md) for a second example against another shelf — the two
  methods agree in every case shown in this reference, differing only in their
  type-promotion guarantee for non-`Float64` source data.

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`truediv()`](truediv.md).

## Returns

`Shelf`
    A new `Float64` shelf holding `other / (*this)`, elementwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide a scalar by every value.

<!-- example: table/reference/shelf/rtruediv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.rtruediv(4.0);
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

Two scalars on the left.

<!-- example: table/reference/shelf/rtruediv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  std::cout << s << "\n";
  std::cout << s.rtruediv(12.0) << "\n";
  std::cout << s.rtruediv(1.0) << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  3
ptype: Series

0  3
1  12
2  4
ptype: Series

0  0.25
1  1
2  0.3333333333
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rtruediv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.rtruediv(4.0);
  } catch (const pluss::Error& e) {
    std::cout << "rtruediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rtruediv: Shelf::rtruediv(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::truediv`](truediv.md): the forward form.
- [`Shelf::rdiv`](rdiv.md): the more permissive reflected counterpart.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rsub.html">
    <span class="label">Previous</span>
    <span class="title">rsub</span>
  </a>
  <a class="next-link" href="rxor.html">
    <span class="label">Next</span>
    <span class="title">rxor</span>
  </a>
</div>


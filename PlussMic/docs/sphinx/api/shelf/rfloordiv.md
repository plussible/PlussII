<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0cf6d3d96fd0 -->

# Shelf::rfloordiv

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rfloordiv(double other) const
Shelf Shelf::rfloordiv(const Shelf& other) const
```

## What It Does

The reflected form of [`floordiv()`](floordiv.md) — computes
`floor(other / (*this))` instead of `floor((*this) / other)`.

- `amounts.rfloordiv(x)` always equals `floor(x / amounts)` — the mirror image of
  [`floordiv()`](floordiv.md).
- See [`rmod()`](rmod.md) for the complementary reflected remainder.

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`floordiv()`](floordiv.md).

## Returns

`Shelf`
    A new shelf holding `floor(other / (*this))`, elementwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Floor-divide a scalar by every value.

<!-- example: table/reference/shelf/rfloordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto out = amounts.rfloordiv(100.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  5
1  3
2  3
ptype: Series
```
<!-- /example -->

### Example 2

Reflected against another shelf.

<!-- example: table/reference/shelf/rfloordiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto multiples = Shelf(pluss::make_series({50.0, 80.0, 90.0}));
  auto out_pair = amounts.rfloordiv(multiples);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2
1  3
2  2
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rfloordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  Shelf bad;
  try {
    auto out = bad.rfloordiv(100.0);
  } catch (const pluss::Error& e) {
    std::cout << "rfloordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rfloordiv: Shelf::rfloordiv(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::floordiv`](floordiv.md): the forward form.
- [`Shelf::rmod`](rmod.md): the complementary reflected remainder operator.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="replace.html">
    <span class="label">Previous</span>
    <span class="title">replace</span>
  </a>
  <a class="next-link" href="rmod.html">
    <span class="label">Next</span>
    <span class="title">rmod</span>
  </a>
</div>


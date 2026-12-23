<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fb683bbc2767 -->

# Shelf::rsub

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rsub(double other) const
Shelf Shelf::rsub(const Shelf& other) const
```

## What It Does

The reflected form of [`sub()`](sub.md). Since subtraction is **not** commutative,
`rsub()` genuinely differs from `sub()` — it computes `other - (*this)` instead of
`(*this) - other`.

- `prices.rsub(x)` always equals `x - prices` (or, for the `Shelf` overload,
  `boost.sub(prices)`) — the mirror image of [`sub()`](sub.md), not a synonym for it.
- See [`add()`](add.md) for the family-wide shared mechanics (positional matching,
  length-mismatch throw).

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`sub()`](sub.md).

## Returns

`Shelf`
    A new shelf holding `other - (*this)`, elementwise.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Subtract every value from a scalar.

<!-- example: table/reference/shelf/rsub_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.rsub(5.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  -5
1  -15
2  -25
ptype: Series
```
<!-- /example -->

### Example 2

Reflected against another shelf — equivalent to calling `sub()` with the operands swapped.

<!-- example: table/reference/shelf/rsub_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto boost = Shelf(pluss::make_series({2.0, 4.0, 5.0}));
  auto out_pair = prices.rsub(boost);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  -8
1  -16
2  -25
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/rsub_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.rsub(1.0);
    std::cout << "rsub: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::rsub(double): unsupported payload for operator '-' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rsub_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.rsub(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "rsub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rsub: Shelf::rsub(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::sub`](sub.md): the forward form.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rstrip.html">
    <span class="label">Previous</span>
    <span class="title">rstrip</span>
  </a>
  <a class="next-link" href="rtruediv.html">
    <span class="label">Next</span>
    <span class="title">rtruediv</span>
  </a>
</div>


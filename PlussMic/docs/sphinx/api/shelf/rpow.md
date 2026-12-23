<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7734ea08ded3 -->

# Shelf::rpow

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rpow(double other) const
Shelf Shelf::rpow(const Shelf& other) const
```

## What It Does

The reflected form of [`pow()`](pow.md) — computes `other ^ (*this)` instead of
`(*this) ^ other`.

- `base.rpow(x)` always equals `x ^ base` — the mirror image of [`pow()`](pow.md).

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`pow()`](pow.md).

## Returns

`Shelf`
    A new `Float64` shelf holding `other ^ (*this)`, elementwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Raise a scalar to each value's power.

<!-- example: table/reference/shelf/rpow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = base.rpow(3.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  9
1  27
2  81
ptype: Series
```
<!-- /example -->

### Example 2

Reflected against another shelf.

<!-- example: table/reference/shelf/rpow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto exps = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out_pair = base.rpow(exps);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  8
2  81
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rpow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  Shelf bad;
  try {
    auto out = bad.rpow(3.0);
  } catch (const pluss::Error& e) {
    std::cout << "rpow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rpow: Shelf::rpow(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::pow`](pow.md): the forward form.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="round.html">
    <span class="label">Previous</span>
    <span class="title">round</span>
  </a>
  <a class="next-link" href="rstrip.html">
    <span class="label">Next</span>
    <span class="title">rstrip</span>
  </a>
</div>


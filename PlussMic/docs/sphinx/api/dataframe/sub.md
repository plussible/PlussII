<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e2e4fcd7df16 -->

# DataFrame::sub

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::sub(double other) const
DataFrame DataFrame::sub(const DataFrame& other) const
DataFrame DataFrame::sub(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::sub(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::sub(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::sub(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of elementwise subtraction. `sub()` shares the exact same
overload shape and alignment rules as [`add()`](add.md), [`mul()`](mul.md),
[`div()`](div.md), and the rest of the arithmetic family — see `add()`'s
"What It Does" for the full explanation of the scalar/frame/Shelf operand shapes and
the `axis`/`options` parameters. Unlike addition, subtraction is not commutative, so
operand order matters: `a.sub(b)` computes `a - b`, not `b - a`. Use
[`rsub()`](rsub.md) when you specifically want `other - a` with `a`'s shape driving
the result.

- Non-numeric features are always left unchanged.
- Subtraction is not commutative: `a.sub(b)` computes `a - b`. For `b - a` with `a`
  driving the result shape, use [`rsub()`](rsub.md).
- Shares its full overload shape, alignment semantics, and `AlignOptions` behavior with
  [`add()`](add.md), [`mul()`](mul.md), [`div()`](div.md), [`truediv()`](truediv.md),
  [`floordiv()`](floordiv.md), [`mod()`](mod.md), and [`pow()`](pow.md).

## Parameters

**other**

The right-hand operand, subtracted from the current frame: `double` (broadcast
scalar), `const DataFrame&` (aligned frame-to-frame), or `const Shelf&` (broadcast
per `axis`).

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`add()`](add.md)'s `axis`: `Axis::Feature` (default) supplies one
value per feature; `Axis::Case` supplies one value per case.

**options** (`AlignOptions`, optional)

Same meaning as [`add()`](add.md)'s `options`: controls alignment and missing-value
handling for the `DataFrame`/`Shelf` overloads.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature reduced by
    `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Subtract a scalar from every numeric feature.

<!-- example: table/reference/dataframe/sub_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = prices.sub(1.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | units  price
-------------------
a    | 1      9    
b    | 4      19   
c    | 0      29   
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Subtract another aligned frame, feature-by-feature.

<!-- example: table/reference/dataframe/sub_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto fees = DataFrame({
      {"units", pluss::make_series({1.0, 1.0, 0.0})},
      {"price", pluss::make_series({2.0, 2.0, 2.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = prices.sub(fees);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | units  price
-------------------
a    | 1      8    
b    | 4      18   
c    | 1      28   
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

Subtract a `Shelf` with one value per case (`Axis::Case`) — a per-row adjustment applied across every feature in that row.

<!-- example: table/reference/dataframe/sub_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_case_discount = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out = prices.sub(per_case_discount, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | units  price
-------------------
a    |  1     9    
b    |  3     18   
c    | -2     27   
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/sub_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.sub(other);
    std::cout << "sub: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::sub(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/sub_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.sub(1.0);
  } catch (const pluss::Error& e) {
    std::cout << "sub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sub: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::add`](add.md): the full explanation of the shared operand shapes and
  `axis`/`options` parameters this family uses.
- [`DataFrame::rsub`](rsub.md): the reflected form, computing `other - frame`.
- [`DataFrame::compare`](compare.md): cell-by-cell comparison instead of arithmetic
  combination.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="std.html">
    <span class="label">Previous</span>
    <span class="title">std</span>
  </a>
  <a class="next-link" href="sum.html">
    <span class="label">Next</span>
    <span class="title">sum</span>
  </a>
</div>


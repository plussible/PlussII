<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f9c180508282 -->

# DataFrame::mul

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::mul(double other) const
DataFrame DataFrame::mul(const DataFrame& other) const
DataFrame DataFrame::mul(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::mul(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::mul(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::mul(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of elementwise multiplication. `mul()` shares the exact same
overload shape and alignment rules as [`add()`](add.md) and the rest of the
arithmetic family — see `add()`'s "What It Does" for the full explanation of the
scalar/frame/Shelf operand shapes and the `axis`/`options` parameters.

A common use is rescaling a feature (unit conversion, currency conversion, applying a
tax or discount rate) without hand-writing a loop over cells.

- Non-numeric features are always left unchanged.
- Multiplication is commutative, so `a.mul(b)` and `b.mul(a)` (or the reflected
  [`rmul()`](rmul.md)) produce the same result for a shared shape.
- Shares its full overload shape, alignment semantics, and `AlignOptions` behavior with
  [`add()`](add.md), [`sub()`](sub.md), [`div()`](div.md), [`truediv()`](truediv.md),
  [`floordiv()`](floordiv.md), [`mod()`](mod.md), and [`pow()`](pow.md).

## Parameters

**other**

The right-hand operand, multiplied against the current frame: `double` (broadcast
scalar), `const DataFrame&` (aligned frame-to-frame), or `const Shelf&` (broadcast
per `axis`).

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`add()`](add.md)'s `axis`: `Axis::Feature` (default) supplies one
value per feature; `Axis::Case` supplies one value per case.

**options** (`AlignOptions`, optional)

Same meaning as [`add()`](add.md)'s `options`.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature multiplied by
    `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Scale every numeric feature by a constant factor.

<!-- example: table/reference/dataframe/mul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = prices.mul(2.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | units  price
-------------------
a    | 4      20   
b    | 10     40   
c    | 2      60   
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Multiply by a `Shelf` with one value per feature (`Axis::Feature`, the default) — apply a different scale factor to each column.

<!-- example: table/reference/dataframe/mul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_feature_scale = Shelf(pluss::make_series({10.0, 0.9})); // units x10, price x0.9
  auto out = prices.mul(per_feature_scale);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | units  price
-------------------
a    | 20     9    
b    | 50     18   
c    | 10     27   
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/mul_3.cpp -->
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
    auto r = df.mul(other);
    std::cout << "mul: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::mul(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/mul_4.cpp -->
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
    auto out = bad.mul(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "mul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mul: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::add`](add.md): the full explanation of the shared operand shapes and
  `axis`/`options` parameters this family uses.
- [`DataFrame::div`](div.md) / [`DataFrame::truediv`](truediv.md): the corresponding
  division methods.
- [`DataFrame::assign`](assign.md): compute and attach a scaled feature as a new
  column instead of transforming existing ones in place.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mode.html">
    <span class="label">Previous</span>
    <span class="title">mode</span>
  </a>
  <a class="next-link" href="ncases.html">
    <span class="label">Next</span>
    <span class="title">ncases</span>
  </a>
</div>


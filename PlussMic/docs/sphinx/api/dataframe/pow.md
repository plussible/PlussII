<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0a5ff6189402 -->

# DataFrame::pow

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::pow(double other) const
DataFrame DataFrame::pow(const DataFrame& other) const
DataFrame DataFrame::pow(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::pow(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::pow(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::pow(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of elementwise exponentiation: raises every numeric feature to
the power of `other`. `pow()` shares the exact same six-overload shape and alignment
rules as [`add()`](add.md) and the rest of the arithmetic family
(`add`, [`sub`](sub.md), [`mul`](mul.md), [`div`](div.md), [`truediv`](truediv.md),
[`floordiv`](floordiv.md), [`mod`](mod.md)) — only the operation itself differs. See
`add()`'s "What It Does" for the general explanation of why each shape exists; this
page demonstrates every one of them with `pow()`'s own numbers.

- Non-numeric features are always left unchanged.
- Unlike the other arithmetic methods in this family, `pow()` always evaluates
  feature-by-feature rather than as a single batched matrix operation internally —
  this is an implementation detail with no observable effect on the result.
- Shares its full overload shape, alignment semantics, and `AlignOptions` behavior with
  [`add()`](add.md), [`sub()`](sub.md), [`mul()`](mul.md), [`div()`](div.md),
  [`floordiv()`](floordiv.md), and [`mod()`](mod.md).

## Parameters

**other**

The right-hand operand (the exponent), in one of three shapes:

- `double`: one scalar exponent, applied to every numeric feature.
- `const DataFrame&`: another frame supplying one exponent per cell, after the two
  frames are aligned.
- `const Shelf&`: one column of exponents, broadcast according to `axis`.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

- `Axis::Feature` (the default): `other` supplies **one exponent per feature** — its
  length must match `nfeatures()`. Feature `i`'s exponent is applied to every case in
  column `i`.
- `Axis::Case`: `other` supplies **one exponent per case** — its length must match
  `ncases()`. Case `i`'s exponent is applied across every feature in row `i`.

**options** (`AlignOptions`, optional)

Controls how the `DataFrame` or `Shelf` right-hand operand is aligned to the current
frame before the exponentiation runs (by position, case label, or feature name), and
how missing values are filled during alignment. Defaults to strict positional
alignment (`AlignBy::Pos`).

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature raised to the
    power of `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Raise every numeric feature to a scalar power.

<!-- example: table/reference/dataframe/pow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));

  std::cout << values; std::cout << "\n";
  auto out = values.pow(2.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | base  scale
------------------
a    | 2     10   
b    | 3     20   
c    | 4     30   
------------------
[3 cs x 2 feat]
==================
     | base  scale
------------------
a    | 4     100  
b    | 9     400  
c    | 16    900  
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Raise each feature to its own exponent via a `Shelf` with one value per feature (`Axis::Feature`, the default) — `base` gets `^2`, `scale` gets `^3`.

<!-- example: table/reference/dataframe/pow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_feature_exp = Shelf(pluss::make_series({2.0, 3.0}));
  auto out = values.pow(per_feature_exp);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | base  scale
------------------
a    | 4     1000 
b    | 9     8000 
c    | 16    27000
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

Raise each *case* to its own exponent instead (`Axis::Case`) — row `a` gets `^1`, row `b` gets `^2`, row `c` gets `^3`, applied across every feature in that row.

<!-- example: table/reference/dataframe/pow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_case_exp = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out = values.pow(per_case_exp, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | base  scale
------------------
a    | 2     10   
b    | 9     400  
c    | 64    27000
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

Raise by another `DataFrame` using the default (`const DataFrame&`) overload — a plain positional pairing that ignores both frames' case labels.

<!-- example: table/reference/dataframe/pow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto exponents = DataFrame({
      {"col1", Shelf(pluss::make_series({3.0, 1.0, 2.0}))},
      {"col2", Shelf(pluss::make_series({1.0, 2.0, 1.0}))},
  }, Shelf(pluss::make_note({"x", "y", "z"})));
  std::cout << exponents; std::cout << "\n";

  auto out = values.pow(exponents);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | col1  col2
-----------------
x    | 3     1   
y    | 1     2   
z    | 2     1   
-----------------
[3 cs x 2 feat]
==================
     | base  scale
------------------
a    | 8     10   
b    | 3     400  
c    | 16    30   
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

The exact same `exponents` values as Example 4, but with the case labels shuffled to `c`, `a`, `b` instead of `x`, `y`, `z` — now using `AlignOptions{.align = AlignBy::Caselbl}` to pair rows by case label instead of physical position.

<!-- example: table/reference/dataframe/pow_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto exponents_by_label = DataFrame({
      {"col1", Shelf(pluss::make_series({3.0, 1.0, 2.0}))},
      {"col2", Shelf(pluss::make_series({1.0, 2.0, 1.0}))},
  }, Shelf(pluss::make_note({"c", "a", "b"})));
  std::cout << exponents_by_label; std::cout << "\n";

  auto out = values.pow(exponents_by_label, AlignOptions{.align = AlignBy::Caselbl});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | col1  col2
-----------------
c    | 3     1   
a    | 1     2   
b    | 2     1   
-----------------
[3 cs x 2 feat]
==================
     | base  scale
------------------
a    | 2     100  
b    | 9     20   
c    | 64    30   
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/pow_6.cpp -->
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
    auto r = df.pow(other);
    std::cout << "pow: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::pow(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/pow_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.pow(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "pow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pow: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::add`](add.md): the full explanation of the shared operand shapes and
  `axis`/`options` parameters this family uses.
- [`DataFrame::rpow`](rpow.md): the reflected form, computing `other ^ frame`.
- [`DataFrame::mul`](mul.md): repeated addition's multiplicative cousin, for scaling
  rather than exponentiating.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plot3d.html">
    <span class="label">Previous</span>
    <span class="title">plot3d</span>
  </a>
  <a class="next-link" href="prod.html">
    <span class="label">Next</span>
    <span class="title">prod</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1b667c74756 -->

# DataFrame::floordiv

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::floordiv(double other) const
DataFrame DataFrame::floordiv(const DataFrame& other) const
DataFrame DataFrame::floordiv(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::floordiv(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::floordiv(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::floordiv(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of floor division: divide, then round down to the nearest whole
number. `floordiv()` shares the exact same six-overload shape and alignment rules as
[`add()`](add.md) and the rest of the arithmetic family, but is the one member of the
family whose result is genuinely different from [`div()`](div.md)/[`truediv()`](truediv.md)
— those two perform ordinary division, while `floordiv()` always floors the quotient
afterward. Every example on this page uses the identical dataset and divisors as
[`mod()`](mod.md)'s own examples, since the two satisfy
`x == divisor * x.floordiv(divisor) + x.mod(divisor)`.

- Non-numeric features are always left unchanged.
- `floordiv()` is the one member of this arithmetic family that differs from
  `div()`/`truediv()` in its actual result, not just its name — it always rounds the
  quotient down to the nearest whole number.
- Shares its full overload shape, alignment semantics, and `AlignOptions` behavior with
  [`add()`](add.md), [`sub()`](sub.md), [`mul()`](mul.md), [`div()`](div.md),
  [`mod()`](mod.md), and [`pow()`](pow.md).

## Parameters

**other**

The right-hand operand (the divisor), in one of three shapes:

- `double`: one scalar divisor, applied to every numeric feature.
- `const DataFrame&`: another frame supplying one divisor per cell, after the two
  frames are aligned.
- `const Shelf&`: one column of divisors, broadcast according to `axis`.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

- `Axis::Feature` (the default): `other` supplies **one divisor per feature**.
- `Axis::Case`: `other` supplies **one divisor per case**.

**options** (`AlignOptions`, optional)

Same meaning as [`add()`](add.md)'s `options`. Defaults to strict positional
alignment (`AlignBy::Pos`).

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature floor-divided by
    `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Floor-divide every numeric feature by a scalar.

<!-- example: table/reference/dataframe/floordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));

  std::cout << counts; std::cout << "\n";
  auto out = counts.floordiv(2.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | total  extra
-------------------
a    | 7      15   
b    | 9      22   
c    | 10     13   
-------------------
[3 cs x 2 feat]
===================
     | total  extra
-------------------
a    | 3      7    
b    | 4      11   
c    | 5      6    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

A `Shelf` with one divisor per feature (`Axis::Feature`, the default) — `total` is floor-divided by `2`, `extra` by `3`.

<!-- example: table/reference/dataframe/floordiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_feature_divisor = Shelf(pluss::make_series({2.0, 3.0}));
  auto out = counts.floordiv(per_feature_divisor);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | total  extra
-------------------
a    | 3      5    
b    | 4      7    
c    | 5      4    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

A `Shelf` with one divisor per *case* instead (`Axis::Case`) — row `a`'s divisor is `2`, row `b`'s is `3`, row `c`'s is `4`.

<!-- example: table/reference/dataframe/floordiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_case_divisor = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = counts.floordiv(per_case_divisor, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | total  extra
-------------------
a    | 3      7    
b    | 3      7    
c    | 2      3    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

Divide by another `DataFrame` using the default (`const DataFrame&`) overload — a plain positional pairing that ignores both frames' case labels.

<!-- example: table/reference/dataframe/floordiv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto divisors = DataFrame({
      {"col1", Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"col2", Shelf(pluss::make_series({4.0, 5.0, 3.0}))},
  }, Shelf(pluss::make_note({"x", "y", "z"})));
  std::cout << divisors; std::cout << "\n";

  auto out = counts.floordiv(divisors);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | col1  col2
-----------------
x    | 2     4   
y    | 3     5   
z    | 4     3   
-----------------
[3 cs x 2 feat]
===================
     | total  extra
-------------------
a    | 3      3    
b    | 3      4    
c    | 2      4    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

The exact same `divisors` values, but with the case labels shuffled to `c`, `a`, `b` — now using `AlignOptions{.align = AlignBy::Caselbl}` to pair rows by case label instead of physical position.

<!-- example: table/reference/dataframe/floordiv_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto divisors_by_label = DataFrame({
      {"col1", Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"col2", Shelf(pluss::make_series({4.0, 5.0, 3.0}))},
  }, Shelf(pluss::make_note({"c", "a", "b"})));
  std::cout << divisors_by_label; std::cout << "\n";

  auto out = counts.floordiv(divisors_by_label, AlignOptions{.align = AlignBy::Caselbl});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | col1  col2
-----------------
c    | 2     4   
a    | 3     5   
b    | 4     3   
-----------------
[3 cs x 2 feat]
===================
     | total  extra
-------------------
a    | 2      3    
b    | 2      7    
c    | 5      3    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/floordiv_6.cpp -->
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
    auto r = df.floordiv(other);
    std::cout << "floordiv: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::floordiv(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/floordiv_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.floordiv(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "floordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
floordiv: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::div`](div.md) / [`DataFrame::truediv`](truediv.md): ordinary division,
  without flooring.
- [`DataFrame::mod`](mod.md): the remainder left over after floor division, using the
  identical dataset and divisors as this page's examples.
- [`DataFrame::round`](round.md): round to a given decimal precision instead of always
  flooring.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="flow.html">
    <span class="label">Next</span>
    <span class="title">flow</span>
  </a>
</div>


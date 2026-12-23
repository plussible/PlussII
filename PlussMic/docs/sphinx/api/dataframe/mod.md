<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: df23cc521cc4 -->

# DataFrame::mod

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::mod(double other) const
DataFrame DataFrame::mod(const DataFrame& other) const
DataFrame DataFrame::mod(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::mod(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::mod(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::mod(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of elementwise remainder (modulo). `mod()` shares the exact same
six-overload shape and alignment rules as [`add()`](add.md) and the rest of the
arithmetic family — see `add()`'s "What It Does" for the general explanation of the
scalar/frame/`Shelf` operand shapes and the `axis`/`options` parameters. `mod()` is
the natural companion to [`floordiv()`](floordiv.md): together they satisfy
`x == divisor * x.floordiv(divisor) + x.mod(divisor)` — every example on this page
uses the identical dataset and divisors as `floordiv()`'s own examples so the two
pages can be compared side by side.

- Non-numeric features are always left unchanged.
- `mod()` and [`floordiv()`](floordiv.md) are complementary: the floor-divided
  quotient times the divisor, plus the remainder from `mod()`, reconstructs the
  original value.
- Shares its full overload shape, alignment semantics, and `AlignOptions` behavior with
  [`add()`](add.md), [`sub()`](sub.md), [`mul()`](mul.md), [`div()`](div.md),
  [`floordiv()`](floordiv.md), and [`pow()`](pow.md).

## Parameters

**other**

The right-hand operand (the divisor), in one of three shapes:

- `double`: one scalar divisor, applied to every numeric feature.
- `const DataFrame&`: another frame supplying one divisor per cell, after the two
  frames are aligned.
- `const Shelf&`: one column of divisors, broadcast according to `axis`.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

- `Axis::Feature` (the default): `other` supplies **one divisor per feature** — its
  length must match `nfeatures()`.
- `Axis::Case`: `other` supplies **one divisor per case** — its length must match
  `ncases()`.

**options** (`AlignOptions`, optional)

Same meaning as [`add()`](add.md)'s `options` — controls how a `DataFrame`/`Shelf`
divisor is aligned before the remainder is computed. Defaults to strict positional
alignment (`AlignBy::Pos`).

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by its
    remainder after dividing by `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Take the remainder of every numeric feature against a scalar divisor.

<!-- example: table/reference/dataframe/mod_1.cpp -->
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
  auto out = counts.mod(2.0);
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
a    | 1      1    
b    | 1      0    
c    | 0      1    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

A `Shelf` with one divisor per feature (`Axis::Feature`, the default) — `total` is taken mod `2`, `extra` mod `3`.

<!-- example: table/reference/dataframe/mod_2.cpp -->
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
  auto out = counts.mod(per_feature_divisor);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | total  extra
-------------------
a    | 1      0    
b    | 1      1    
c    | 0      1    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

A `Shelf` with one divisor per *case* instead (`Axis::Case`) — row `a`'s divisor is `2`, row `b`'s is `3`, row `c`'s is `4`, applied across both features in that row.

<!-- example: table/reference/dataframe/mod_3.cpp -->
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
  auto out = counts.mod(per_case_divisor, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | total  extra
-------------------
a    | 1      1    
b    | 0      1    
c    | 2      1    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

Divide by another `DataFrame` using the default (`const DataFrame&`) overload — a plain positional pairing that ignores both frames' case labels.

<!-- example: table/reference/dataframe/mod_4.cpp -->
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

  auto out = counts.mod(divisors);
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
a    | 1      3    
b    | 0      2    
c    | 2      1    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

The exact same `divisors` values, but with the case labels shuffled to `c`, `a`, `b` — now using `AlignOptions{.align = AlignBy::Caselbl}` to pair rows by case label instead of physical position.

<!-- example: table/reference/dataframe/mod_5.cpp -->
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

  auto out = counts.mod(divisors_by_label, AlignOptions{.align = AlignBy::Caselbl});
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
a    | 1      0    
b    | 1      1    
c    | 0      1    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/mod_6.cpp -->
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
    auto r = df.mod(other);
    std::cout << "mod: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::mod(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/mod_7.cpp -->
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
    auto out = bad.mod(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "mod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mod: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::floordiv`](floordiv.md): the matching floor-division quotient, using
  the identical dataset and divisors as this page's examples.
- [`DataFrame::div`](div.md) / [`DataFrame::truediv`](truediv.md): ordinary division,
  without a remainder.
- [`DataFrame::rmod`](rmod.md): the reflected form, computing `other mod frame`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min.html">
    <span class="label">Previous</span>
    <span class="title">min</span>
  </a>
  <a class="next-link" href="mode.html">
    <span class="label">Next</span>
    <span class="title">mode</span>
  </a>
</div>


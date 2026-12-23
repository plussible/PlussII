<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dcae0208eb69 -->

# DataFrame::exp

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::exp() const
```

## What It Does

Applies the natural exponential function (`e^x`) elementwise to every numeric feature,
leaving non-numeric features (`Note`, `Timeline`, `TimeIndex`) unchanged — the same
delegation pattern as [`abs()`](abs.md) and [`round()`](round.md). Non-float numeric
features are upcast to `float64` first, since `e^x` is rarely a whole number even for
integer `x`.

- Non-numeric features are always left unchanged.
- Integer-typed features are upcast to `float64` before exponentiating; the result is
  always a floating-point `Series`.
- No domain restriction: `exp()` is defined for every finite input. Very large inputs
  overflow to `inf` following ordinary floating-point behavior, rather than throwing.
- `exp()` is the inverse of [`log()`](log.md): `x.log().exp()` reconstructs `x` (up to
  floating-point precision) for every positive value in `x`.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by
    `e` raised to that value. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Exponentiate a numeric feature.

<!-- example: table/reference/dataframe/exp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({0.0, 1.0, 2.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.exp();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | x          
------------------
a    | 1          
b    | 2.718281828
c    | 7.389056099
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Exponentials of a small frame; zero maps to one.

<!-- example: table/reference/dataframe/exp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({-1.5, 2.0, -3.0}))},
      {"b", Shelf(pluss::make_series({0.0, -4.0, 6.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.exp() << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | -1.5   0  
1    |  2    -4  
2    | -3     6  
-----------------
[3 cs x 2 feat]
===================================
     | a              b            
-----------------------------------
0    | 0.2231301601   1            
1    | 7.389056099    0.01831563889
2    | 0.04978706837  403.4287935  
-----------------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/exp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({0.0, 1.0, 2.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.exp();
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
exp: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::log`](log.md): the inverse operation, and where domain restrictions
  (negative/zero inputs) actually apply.
- [`DataFrame::abs`](abs.md), [`DataFrame::round`](round.md): other elementwise
  numeric-only transforms sharing this same non-numeric passthrough behavior.
- [`DataFrame::pow`](pow.md): exponentiate by an arbitrary base/exponent pair instead
  of fixing the base at `e`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="equals.html">
    <span class="label">Previous</span>
    <span class="title">equals</span>
  </a>
  <a class="next-link" href="extend.html">
    <span class="label">Next</span>
    <span class="title">extend</span>
  </a>
</div>


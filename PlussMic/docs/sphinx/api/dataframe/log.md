<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 55095b828ba9 -->

# DataFrame::log

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::log() const
```

## What It Does

Applies the natural logarithm (`ln`) elementwise to every numeric feature, leaving
non-numeric features (`Note`, `Timeline`, `TimeIndex`) unchanged — the same
delegation pattern as [`abs()`](abs.md) and [`exp()`](exp.md). Non-float numeric
features are upcast to `float64` first.

```{caution} No domain check — negative or zero inputs produce NaN/-inf, not an error
`log()` does not validate its input's sign before computing. `log(0)` produces `-inf`
and `log(negative)` produces `NaN`, following ordinary floating-point semantics — the
cell's validity mask is untouched, so a `NaN` payload from an out-of-domain input
still reports as a *valid* (non-`NULL`) cell. If you need to guard against this,
check with [`gt()`](gt.md)/[`ge()`](ge.md) before calling `log()`, rather than relying
on the result to flag the problem for you.
```

- Non-numeric features are always left unchanged.
- Integer-typed features are upcast to `float64` before taking the log; the result is
  always a floating-point `Series`.
- `log(0)` yields `-inf` and `log(negative)` yields `NaN` — neither is converted to a
  missing (`NULL`) cell. A pre-existing `NULL` cell in the input stays `NULL` in the
  output, but `log()` never introduces new nulls on its own.
- `log()` is the inverse of [`exp()`](exp.md): `x.exp().log()` reconstructs `x` (up to
  floating-point precision) for every input.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by its
    natural logarithm. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Take the natural log of a numeric feature.

<!-- example: table/reference/dataframe/log_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({1.0, 2.718281828459045, 7.38905609893065})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.log();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 0   
b    | 1   
c    | 2   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Natural logarithms of a frame of positive values.

<!-- example: table/reference/dataframe/log_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.log() << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
================================
     | a            b           
--------------------------------
0    | 0            0.6931471806
1    | 1.386294361  1.098612289 
2    | 2.197224577  1.609437912 
--------------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/log_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.log() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::exp`](exp.md): the inverse operation.
- [`DataFrame::abs`](abs.md), [`DataFrame::round`](round.md): other elementwise
  numeric-only transforms sharing this same non-numeric passthrough behavior.
- [`DataFrame::gt`](gt.md) / [`DataFrame::ge`](ge.md): guard against non-positive
  inputs before calling `log()`, since `log()` itself won't flag them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_txt.html">
    <span class="label">Previous</span>
    <span class="title">load_txt</span>
  </a>
  <a class="next-link" href="lor.html">
    <span class="label">Next</span>
    <span class="title">lor</span>
  </a>
</div>


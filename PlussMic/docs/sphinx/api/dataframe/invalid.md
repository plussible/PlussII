<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ea75a19adafb -->

# DataFrame::invalid

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::invalid(pluss::RangeView<std::string_view> features = {}) const
```

## What It Does

A same-shape boolean mask, like [`isnull()`](isnull.md), but broader for numeric
`Series` features: a cell is `true` if it is either genuinely missing (masked `NULL`,
the only thing `isnull()` catches) **or** a non-finite floating-point value — `NaN` or
`+/-Infinity` — even when that value carries no validity mask at all. For every
non-`Series` feature kind (`Note`, `Timeline`, `TimeIndex`), `invalid()` is identical
to `isnull()` — there is no equivalent "non-finite" concept for those kinds.

This distinction matters in practice: a raw `NaN` sitting in a `Series` column that was
never explicitly masked as missing (for example, produced by a `0.0 / 0.0` upstream) is
invisible to `isnull()`, but is caught by `invalid()`.

- `invalid` is the union of the three kinds: `true` for `NULL` ([`isnull`](isnull.md)), `NaN` ([`isnan`](isnan.md)) and both infinities ([`isinf`](isinf.md)). Its partners are [`dropinvalid`](dropinvalid.md) and [`fillinvalid`](fillinvalid.md). See [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- For any non-`Series` feature, `invalid()` and `isnull()` produce identical results —
  the "non-finite" extension only applies to numeric `Series` data, since concepts like
  `NaN` and `Infinity` are specific to floating-point representation.
- A masked-`NULL` `Series` cell is always `true` under `invalid()` too, whatever its
  underlying (masked-over) raw bits happen to be — being masked is sufficient on its
  own, independent of the finiteness check.
- Use `invalid()` instead of `isnull()` whenever upstream numeric computation (division,
  logarithms, and similar) could have produced `NaN` or `Infinity` without an explicit
  validity mask ever being attached.

## Parameters

**features** (`pluss::RangeView<std::string_view>`, default `{}`)

Feature names to check. Leave empty (the default) to check every feature on the frame;
pass a subset to restrict the result to just those columns.

## Returns

`DataFrame`
    A frame with the same case axis as the source and one boolean feature per checked
    column: `true` where that cell is either masked-`NULL` or (for a `Series` feature)
    non-finite; `false` elsewhere.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Contrast `invalid()` against `isnull()` on a frame with both an unmasked `NaN` and a genuinely masked null.

<!-- example: table/reference/dataframe/invalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), 3.0, 0.0}),
                  pluss::make_series({true, true, true, false}, pluss::ScalarType::Bool))},
      {"b", Shelf(pluss::make_note({"x", "y", "", "z"}),
                  pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool))},
  });
  std::cout << readings; std::cout << "\n";
  std::cout << readings.isnull();
  std::cout << readings.invalid();
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     x   
1    | NaN   y   
2    | 3     NULL
3    | NULL  z   
-----------------
[4 cs x 2 feat]
===================
     | a      b    
-------------------
0    | false  false
1    | false  false
2    | false  true 
3    | true   false
-------------------
[4 cs x 2 feat]===================
     | a      b    
-------------------
0    | false  false
1    | true   false
2    | false  true 
3    | true   false
-------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/invalid_2.cpp -->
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
    auto r = df.invalid({"nope"});
    std::cout << "invalid: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::invalid: unknown feature 'nope'
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/invalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), 3.0, 0.0}),
                  pluss::make_series({true, true, true, false}, pluss::ScalarType::Bool))},
      {"b", Shelf(pluss::make_note({"x", "y", "", "z"}),
                  pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool))},
  });
  DataFrame bad;
  try {
    std::cout << bad.invalid();
  } catch (const pluss::Error& e) {
    std::cout << "invalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
invalid: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::isnull`](isnull.md): the narrower mask — masked-`NULL` only, with no
  finiteness check on `Series` features.
- [`DataFrame::notnull`](notnull.md): the inverse of `isnull()` specifically (not the
  inverse of `invalid()`).
- [`DataFrame::fillnull`](fillnull.md) / [`DataFrame::dropnull`](dropnull.md): act on
  missing cells once you've located them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="interp.html">
    <span class="label">Previous</span>
    <span class="title">interp</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>


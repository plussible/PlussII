<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c822a84bdffa -->

# Shelf::isfinite

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::isfinite() const
```

## What It Does

Returns a `Bool`-typed `Series` shelf, same length as `*this`, marking `true`
wherever the value is both a real finite number (not `NaN`, not `±Inf`) **and**
valid (not `NULL`). Requires the shelf to be `Series`-kind. Unlike
[`isnan()`](isnan.md), which checks the numeric value alone, `isfinite()` combines
the numeric check with the validity mask — a masked-`NULL` cell is `false` here even
if its underlying stored value happens to be an ordinary finite number.

- `isfinite` is `false` for `NaN`, for both infinities and for a missing cell, and `true` for every ordinary number; it is the complement of [`invalid`](invalid.md). See [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- Requires the calling shelf to be `Series`-kind.
- Combines a numeric finiteness check with the validity mask — `false` for `NaN`,
  `±Inf`, *and* masked-`NULL` cells.
- The exact opposite question `NaN`-only checks like [`isnan()`](isnan.md) answer:
  `isfinite()` folds in validity too, `isnan()` doesn't.

## Parameters

`None`

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as `*this`.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`isfinite()` is `false` for `NaN`, `Inf`, and masked-`NULL` cells alike — only a genuinely valid, finite value is `true`.

<!-- example: table/reference/shelf/isfinite_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, std::nan(""), std::numeric_limits<double>::infinity(), 4.0}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << readings.isfinite();
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  false
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Series` shelf throws.

<!-- example: table/reference/shelf/isfinite_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.isfinite();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::isfinite is only valid for Series payload
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/isfinite_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.isfinite();
    std::cout << "isfinite: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::isfinite is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/isfinite_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, std::nan(""), std::numeric_limits<double>::infinity(), 4.0}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    std::cout << bad.isfinite();
  } catch (const pluss::Error& e) {
    std::cout << "isfinite: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isfinite: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::isnan`](isnan.md): the numeric-value-only check, without folding in the
  validity mask.
- [`Shelf::isnull`](isnull.md): the validity-mask-only check, without inspecting
  the numeric value.
- [`Shelf::invalid`](invalid.md): the logical inverse of this method (for
  `Series`-kind shelves).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invalid.html">
    <span class="label">Previous</span>
    <span class="title">invalid</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>


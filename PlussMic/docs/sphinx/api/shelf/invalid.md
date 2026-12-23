<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db0065f51ace -->

# Shelf::invalid

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::invalid() const
```

## What It Does

Returns a `Bool`-typed `Series` shelf, same length as `*this`, marking `true`
wherever a cell should be treated as unusable data. The exact meaning depends on
payload kind:

- **`Series`-kind**: `true` for `NULL`, `NaN`, **or** `±Inf` — the union of
  [`isnull()`](isnull.md) and the logical negation of [`isfinite()`](isfinite.md).
  This is a strictly broader check than `isnull()` alone.
- **Every other kind** (`Note`, `Timeline`, `TimeIndex`): `invalid()` is exactly
  [`isnull()`](isnull.md) — there's no separate "not finite" concept for text or
  temporal payloads, so the two checks coincide.

```{important} invalid() is not isfinite()'s exact opposite for masked cells
For `Series`-kind shelves, `invalid()` and [`isfinite()`](isfinite.md) are close to
opposites but computed slightly differently under the hood — `invalid()` is built as
"not finite, or explicitly null," which lands on the same result as `!isfinite()`
for every practical case, but the two are documented separately here because they're
implemented via genuinely different code paths, not simply negated from one another.
```

- `invalid` is the union of the three kinds: `true` for `NULL` ([`isnull`](isnull.md)), `NaN` ([`isnan`](isnan.md)) and both infinities ([`isinf`](isinf.md)). Its partners are [`dropinvalid`](dropinvalid.md) and [`fillinvalid`](fillinvalid.md). See [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- For `Series`-kind shelves, `invalid()` is strictly broader than
  [`isnull()`](isnull.md) — it also catches `NaN` and `±Inf`.
- For every other kind, `invalid()` and `isnull()` produce identical results.
- Always returns a `Bool`-typed `Series` shelf, regardless of the source shelf's
  own kind.

## Parameters

`None`

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as `*this`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

On a `Series`-kind shelf, `invalid()` catches `NULL`, `NaN`, and `Inf` alike.

<!-- example: table/reference/shelf/invalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, std::nan(""), std::numeric_limits<double>::infinity(), 4.0}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << readings.invalid();
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 2

On a `Note`-kind shelf, `invalid()` is exactly `isnull()`.

<!-- example: table/reference/shelf/invalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  std::cout << names.invalid() << "\n";
  std::cout << names.isnull();
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series

0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/invalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    std::cout << bad.invalid() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "invalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
invalid: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::isnull`](isnull.md): the narrower, validity-mask-only check this method
  extends for `Series`-kind shelves.
- [`Shelf::isfinite`](isfinite.md): the near-opposite numeric check.
- [`Shelf::dropnull`](dropnull.md): remove rows rather than just flagging them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="interp.html">
    <span class="label">Previous</span>
    <span class="title">interp</span>
  </a>
  <a class="next-link" href="isfinite.html">
    <span class="label">Next</span>
    <span class="title">isfinite</span>
  </a>
</div>


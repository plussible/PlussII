<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 78deb497182b -->

# Catalog::reciprocal

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::reciprocal() const
```

## What It Does

Returns `1 / x` for every element. It inverts a column without writing a division. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/reciprocal.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- Zero gives `Inf` (or `-Inf` for a negative zero); it never throws.
- A whole-number column is read as `Float64`, so the reciprocal of `4` is 0.25, not 0.
- A missing value stays missing.
- A key that is not a number is kept as it is.

## Parameters

None.

## Returns

A new `Catalog` with the same keys and the same length. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Checklist: two kinds of feature (Example 1), whole numbers with a missing value (Example 2), the edge of the domain (Example 3), a catalog without a value that is refused (Example 4).

### Example 1

Reciprocals of a few values. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/reciprocal_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.5, 2.0, -4.0, 10.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.reciprocal();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  2
1  0.5
2  -0.25
3  0.1
Name: x, ptype: Series
0  a
1  b
2  c
3  d
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: kindle/reference/catalog/reciprocal_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{2, 4, 8, 9}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.reciprocal();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  0.5
1  0.25
2  NULL
3  0.1111111111
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

Zero has no reciprocal and gives infinity.

<!-- example: kindle/reference/catalog/reciprocal_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({0.0, 0.5, -4.0}))},
  });
  const auto result = data.reciprocal();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  inf
1  2
2  -0.25
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/reciprocal_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().reciprocal());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`div`](div.md): division by a scalar or another shelf

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1352814e561f -->

# Catalog::cbrt

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::cbrt() const
```

## What It Does

Applies the cube root to every element. Unlike a power with the exponent `1/3`, it accepts a negative number and keeps its sign, so the cube root of `-8` is `-2`. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/cbrt.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- Zero gives 0; a `NaN` input gives `NaN`.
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

Cube roots of perfect cubes. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/cbrt_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d", "e"}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  -3
1  -2
2  0
3  2
4  3
Name: x, ptype: Series
0  a
1  b
2  c
3  d
4  e
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: kindle/reference/catalog/cbrt_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{1, 8, 64, 65}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  1
1  2
2  NULL
3  4.020725759
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

A negative number has a real cube root, and the result is not a whole number when the input is not a cube.

<!-- example: kindle/reference/catalog/cbrt_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({-10.0, 0.0, 2.0}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  -2.15443469
1  0
2  1.25992105
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/cbrt_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().cbrt());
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

- [`pow`](pow.md): a power with any exponent

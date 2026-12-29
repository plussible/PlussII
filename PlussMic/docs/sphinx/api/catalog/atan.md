<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db8e473c9fa2 -->

# Catalog::atan

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::atan() const
```

## What It Does

Applies the inverse tangent, in radians, to every element. The result lies between −π/2 and π/2. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/atan.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- Every real number has a result; very large values approach ±π/2.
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

Inverse tangents of a few values. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/atan_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-1.0, 0.0, 1.0, 10.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.atan();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  -0.7853981634
1  0
2  0.7853981634
3  1.471127674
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

<!-- example: kindle/reference/catalog/atan_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.atan();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  0
1  0.7853981634
2  NULL
3  1.249045772
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

Very large values approach the ends of the range.

<!-- example: kindle/reference/catalog/atan_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({-1000000000.0, 0.0, 1000000000.0}))},
  });
  const auto result = data.atan();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  -1.570796326
1  0
2  1.570796326
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/atan_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().atan());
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

- [`tan`](tan.md): the function this one inverts

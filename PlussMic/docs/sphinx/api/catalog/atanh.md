<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d1255feda79a -->

# Catalog::atanh

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::atanh() const
```

## What It Does

Applies the inverse hyperbolic tangent, `atanh(x) = ½ ln((1 + x) / (1 − x))`, to every element. It is defined for `-1 < x < 1`. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/atanh.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- `-1` and `1` give `-Inf` and `Inf`; a value outside that range gives `NaN`. It never throws on a value outside the function's domain.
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

Inverse hyperbolic tangents of values inside the open interval. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/atanh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-0.5, 0.0, 0.5, 0.9}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.atanh();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  -0.5493061443
1  0
2  0.5493061443
3  1.47221949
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

<!-- example: kindle/reference/catalog/atanh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{0, 0, 0, 1}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.atanh();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  0
1  0
2  NULL
3  inf
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

The ends of the interval give infinity and a value beyond them gives `NaN`.

<!-- example: kindle/reference/catalog/atanh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({-1.0, 0.0, 1.0, 2.0}))},
  });
  const auto result = data.atanh();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  -inf
1  0
2  inf
3  NaN
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/atanh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().atanh());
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

- [`tanh`](tanh.md): the function this one inverts

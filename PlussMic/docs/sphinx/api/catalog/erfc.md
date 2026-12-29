<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9a6c26039f3d -->

# Catalog::erfc

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::erfc() const
```

## What It Does

Applies the complementary error function, `erfc(x) = 1 − erf(x)`, to every element. Use it for large `x`, where `1 − erf(x)` would lose its digits to rounding. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/erfc.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- The result runs from 2 down to 0 and is 1 at 0.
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

The complementary error function of a few values. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/erfc_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-1.0, 0.0, 0.5, 2.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.erfc();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  1.842700793
1  1
2  0.4795001222
3  0.004677734981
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

<!-- example: kindle/reference/catalog/erfc_2.cpp -->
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
  const auto result = data.erfc();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  1
1  0.1572992071
2  NULL
3  2.2090497e-05
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

For a large value the result keeps small digits that `1 - erf(x)` would round to zero.

<!-- example: kindle/reference/catalog/erfc_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({-3.0, 0.0, 3.0, 10.0}))},
  });
  const auto result = data.erfc();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  1.99997791
1  1
2  2.2090497e-05
3  2.088487584e-45
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/erfc_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().erfc());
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

- [`erf`](erf.md): the function this one complements

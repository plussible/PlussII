<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ee9f64fd2afe -->

# Catalog::acosh

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::acosh() const
```

## What It Does

Applies the inverse hyperbolic cosine, `acosh(x) = ln(x + √(x² − 1))`, to every element. It is defined for `x ≥ 1`. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/acosh.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- A value below 1 gives `NaN`; exactly 1 gives 0. It never throws on a value outside the function's domain.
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

Inverse hyperbolic cosines of values from 1 upwards. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/acosh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 10.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto result = data.acosh();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  0
1  1.316957897
2  2.993222846
Name: x, ptype: Series
0  a
1  b
2  c
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: kindle/reference/catalog/acosh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{1, 5, 9, 10}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.acosh();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  0
1  2.29243167
2  NULL
3  2.993222846
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

A value below 1 has no real result and becomes `NaN`; 1 gives 0.

<!-- example: kindle/reference/catalog/acosh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({0.5, 1.0, 10.0}))},
  });
  const auto result = data.acosh();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  NaN
1  0
2  2.993222846
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/acosh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().acosh());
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

- [`cosh`](cosh.md): the function this one inverts

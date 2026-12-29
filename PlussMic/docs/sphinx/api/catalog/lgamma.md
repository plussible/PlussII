<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f7dd0939eed8 -->

# Catalog::lgamma

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::lgamma() const
```

## What It Does

Applies the natural logarithm of the absolute value of the gamma function, `ln|Γ(x)|`, to every element. For a whole number `n` it is `ln((n − 1)!)`, which stays finite for large `n`. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/lgamma.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- Zero and the negative whole numbers give `Inf`, where the gamma function has poles.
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

The log-gamma of a few values; `lgamma(5)` is `ln(24)`. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/lgamma_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.5, 1.0, 2.0, 5.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.lgamma();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  0.5723649429
1  0
2  0
3  3.17805383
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

<!-- example: kindle/reference/catalog/lgamma_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{1, 3, 10, 11}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.lgamma();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  0
1  0.6931471806
2  NULL
3  15.10441257
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

The poles of the gamma function give infinity, and a large argument stays finite.

<!-- example: kindle/reference/catalog/lgamma_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({0.0, -1.0, 0.5, 100.0}))},
  });
  const auto result = data.lgamma();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  inf
1  inf
2  0.5723649429
3  359.1342054
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/lgamma_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().lgamma());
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

- [`log`](log.md): the natural logarithm

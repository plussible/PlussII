<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 79938c668258 -->

# Catalog::sigmoid

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::sigmoid() const
```

## What It Does

Applies the logistic function, `1 / (1 + e^(−x))`, to every element. It maps every real number into the interval 0 to 1 and is 0.5 at 0. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/sigmoid.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- Large positive values approach 1 and large negative values approach 0 without overflowing.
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

The logistic function of a few values. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/sigmoid_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-2.0, 0.0, 2.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto result = data.sigmoid();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  0.119202922
1  0.5
2  0.880797078
Name: x, ptype: Series
0  a
1  b
2  c
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: kindle/reference/catalog/sigmoid_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{0, 3, 6, 7}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.sigmoid();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  0.5
1  0.9525741268
2  NULL
3  0.9990889488
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

Far from zero the result saturates at the ends of its range.

<!-- example: kindle/reference/catalog/sigmoid_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({-20.0, 0.0, 20.0}))},
  });
  const auto result = data.sigmoid();
  out.writeln(result.keys("edge"));
  return 0;
}
```

Output

```text
0  2.061153618e-09
1  0.5
2  0.9999999979
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be worked on.

<!-- example: kindle/reference/catalog/sigmoid_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().sigmoid());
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

- [`logit`](logit.md): the inverse of this function

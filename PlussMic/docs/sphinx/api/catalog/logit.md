<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 52c0f2145067 -->

# Catalog::logit

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::logit() const
```

## What It Does

Returns the log-odds `ln(p / (1 − p))` of every element. It inverts [`sigmoid`](sigmoid.md): it turns a probability between 0 and 1 into a value on the whole real line. It leaves the catalog you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/logit.md) method, applied to every number.

- Every number key is worked on, cell by cell; a whole-number number key is read as `Float64`.
- 0 gives `-Inf` and 1 gives `Inf`; a value outside 0 to 1 gives `NaN`.
- A whole-number column is read as `Float64`.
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

The log-odds of a few probabilities; `0.5` is even odds, so its result is 0. A text column rides along unchanged.

<!-- example: kindle/reference/catalog/logit_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.1, 0.5, 0.9}))},
      {"name", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto result = data.logit();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
```

Output

```text
0  -2.197224577
1  0
2  2.197224577
Name: x, ptype: Series
0  a
1  b
2  c
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: kindle/reference/catalog/logit_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 1, 2}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.logit();
  out.writeln(result.keys("n"));
  return 0;
}
```

Output

```text
0  -inf
1  inf
2  NULL
3  NaN
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

The ends of the range give infinity and a value outside it gives `NaN`.

<!-- example: kindle/reference/catalog/logit_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({0.0, 0.5, 1.0, 1.5}))},
  });
  const auto result = data.logit();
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

<!-- example: kindle/reference/catalog/logit_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().logit());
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

- [`sigmoid`](sigmoid.md): the inverse of this function

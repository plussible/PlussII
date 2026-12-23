<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7eab62acd409 -->

# Catalog::equals

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
bool pluss::kindle::Catalog::equals(const pluss::kindle::Catalog& other) const
bool pluss::kindle::Catalog::equals(const pluss::kindle::Catalog& other, double atol, double rtol) const
```

## What It Does

Compares two catalogs: the same keys in the same order and the same values. With tolerances, numbers that are close enough are equal.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The catalog to compare with. |
| `atol, rtol` | Absolute and relative tolerance: two numbers are equal when their difference is at most `atol + rtol * |other|`. Without them the numbers must match exactly. |

## Returns

`true` when the catalogs are equal.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Equal contents.

<!-- example: kindle/reference/catalog/equals_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << data.equals(data.copy()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

Different values.

<!-- example: kindle/reference/catalog/equals_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = data.fillnull(0.0).rename("score", "points");
  std::cout << std::boolalpha << data.equals(other) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Values closer than the tolerances count as equal.

<!-- example: kindle/reference/catalog/equals_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = Catalog({{"score", Stream(pluss::make_series({3.0000001, 1.0, 4.0, 2.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  std::cout << std::boolalpha << data.equals(other) << " " << data.equals(other, 1e-3, 0.0) << "\n";
  return 0;
}
```

Output

```text
false true
```
<!-- /example -->

### Example 4

Different key order is not equal.

<!-- example: kindle/reference/catalog/equals_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = data.keys({"visits", "score"});
  std::cout << std::boolalpha << data.equals(other) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/equals_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.equals(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "equals: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
equals: Catalog::equals: undefined catalog. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fingerprint`](fingerprint.md): a number for the contents
- [`compare`](compare.md): show the differences

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eq.html">
    <span class="label">Previous</span>
    <span class="title">eq</span>
  </a>
  <a class="next-link" href="exp.html">
    <span class="label">Next</span>
    <span class="title">exp</span>
  </a>
</div>

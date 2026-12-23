<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f6067d265e62 -->

# Catalog::matmul

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::matmul(const pluss::kindle::Catalog& other) const
```

## What It Does

Multiplies two catalogs as matrices: each entry is a row, each key a column. Every key must be numbers of the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand catalog; its number of entries must equal this catalog's number of keys. |

## Returns

A new `Catalog` with the keys of the other catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Matrix product: the keys of this catalog times the entries of the other.

<!-- example: kindle/reference/catalog/matmul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto m = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
      {"b", Stream(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << m.matmul(m) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [7, 10]                                          
b                        | Series       | Series[float64]  | 2       | [15, 22]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

A non-square product.

<!-- example: kindle/reference/catalog/matmul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto m = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
      {"b", Stream(pluss::make_series({3.0, 4.0}))},
  });
  const auto n = Catalog({
      {"c", Stream(pluss::make_series({1.0, 1.0}))},
  });
  std::cout << m.matmul(n) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [c]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
c                        | Series       | Series[float64]  | 2       | [4, 6]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the number of keys must equal the other's number of entries.

<!-- example: kindle/reference/catalog/matmul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto m = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
      {"b", Stream(pluss::make_series({3.0, 4.0}))},
  });
  const auto n = Catalog({
      {"c", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
  });
  try {
    std::cout << m.matmul(n) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matmul: Catalog::matmul: the number of keys of this catalog must equal the number of entries of the other
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/matmul_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.matmul(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matmul: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stats`](stats.md): summary of keys
- [`tabelize`](tabelize.md): make the catalog rectangular first

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match_keys.html">
    <span class="label">Previous</span>
    <span class="title">match_keys</span>
  </a>
  <a class="next-link" href="max.html">
    <span class="label">Next</span>
    <span class="title">max</span>
  </a>
</div>

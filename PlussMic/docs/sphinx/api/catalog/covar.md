<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b9ba7c053c6a -->

# Catalog::covar

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::covar(const pluss::table::StatisticOptions& options = {}) const
```

## What It Does

Gives the covariance of every pair of numeric keys as a square table.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `ddof` (default 1) is subtracted from the count in the divisor; `min_count` (default 1) is how many entries a pair needs, else its result is missing. |

## Returns

A new `Catalog`, one key and one entry for each numeric key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The covariance of every pair of numeric keys.

<!-- example: kindle/reference/catalog/covar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Stream(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  std::cout << data.covar() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [a, b, c]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 3       | [2.5, 1.5, -2.5]                                 
b                        | Series       | Series[float64]  | 3       | [1.5, 1.5, -1.5]                                 
c                        | Series       | Series[float64]  | 3       | [-2.5, -1.5, 2.5]                                
========================================================================================================================
```
<!-- /example -->

### Example 2

`ddof` 0 divides by n.

<!-- example: kindle/reference/catalog/covar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Stream(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << data.covar(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [a, b, c]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 3       | [2, 1.2, -2]                                     
b                        | Series       | Series[float64]  | 3       | [1.2, 1.2, -1.2]                                 
c                        | Series       | Series[float64]  | 3       | [-2, -1.2, 2]                                    
========================================================================================================================
```
<!-- /example -->

### Example 3

`min_count` is how many entries a pair needs.

<!-- example: kindle/reference/catalog/covar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Stream(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  pluss::table::StatisticOptions options;
  options.min_count = 6;
  std::cout << data.covar(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [a, b, c]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 3       | [NULL, NULL, NULL]                               
b                        | Series       | Series[float64]  | 3       | [NULL, NULL, NULL]                               
c                        | Series       | Series[float64]  | 3       | [NULL, NULL, NULL]                               
========================================================================================================================
```
<!-- /example -->

### Example 4

Ragged keys use the entries both have.

<!-- example: kindle/reference/catalog/covar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Stream(pluss::make_series({2.0, 4.0, 5.0}))},
  });
  std::cout << data.covar() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [x, y]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 2       | [2.5, 1.5]                                       
y                        | Series       | Series[float64]  | 2       | [1.5, 2.33333333333]                             
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/covar_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.covar() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "covar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
covar: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr`](corr.md): correlation
- [`describe`](describe.md): a summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count_kinds.html">
    <span class="label">Previous</span>
    <span class="title">count_kinds</span>
  </a>
  <a class="next-link" href="csmax.html">
    <span class="label">Next</span>
    <span class="title">csmax</span>
  </a>
</div>

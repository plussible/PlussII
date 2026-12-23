<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b75268af5e2e -->

# Catalog::corr

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::corr(pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson) const
```

## What It Does

Gives the correlation of every pair of numeric keys as a square table, using the entries both keys have.

## Parameters

| Parameter | Meaning |
|---|---|
| `method` | `Pearson` (default) for linear association; `Spearman` for rank association; `KendallTau` for the agreement of orderings. |

## Returns

A new `Catalog` with one key for each numeric key and one entry for each, in the same order.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The correlation of every pair of keys.

<!-- example: kindle/reference/catalog/corr_1.cpp -->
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
  std::cout << data.corr() << "\n";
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
a                        | Series       | Series[float64]  | 3       | [1, 0.774596669241, -1]                          
b                        | Series       | Series[float64]  | 3       | [0.774596669241, 1, -0.774596669241]             
c                        | Series       | Series[float64]  | 3       | [-1, -0.774596669241, 1]                         
========================================================================================================================
```
<!-- /example -->

### Example 2

Rank correlation instead of Pearson.

<!-- example: kindle/reference/catalog/corr_2.cpp -->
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
  std::cout << data.corr(pluss::table::ShelfCorrMethod::Spearman) << "\n";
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
a                        | Series       | Series[float64]  | 3       | [1, 0.737864787373, -1]                          
b                        | Series       | Series[float64]  | 3       | [0.737864787373, 1, -0.737864787373]             
c                        | Series       | Series[float64]  | 3       | [-1, -0.737864787373, 1]                         
========================================================================================================================
```
<!-- /example -->

### Example 3

Kendall's tau.

<!-- example: kindle/reference/catalog/corr_3.cpp -->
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
  std::cout << data.corr(pluss::table::ShelfCorrMethod::KendallTau) << "\n";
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
a                        | Series       | Series[float64]  | 3       | [1, 0.67082039325, -1]                           
b                        | Series       | Series[float64]  | 3       | [0.67082039325, 1, -0.67082039325]               
c                        | Series       | Series[float64]  | 3       | [-1, -0.67082039325, 1]                          
========================================================================================================================
```
<!-- /example -->

### Example 4

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/corr_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"a", "b", "c", "d", "e"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
  });
  std::cout << data.corr() << "\n";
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
x                        | Series       | Series[float64]  | 2       | [1, 0.774596669241]                              
y                        | Series       | Series[float64]  | 2       | [0.774596669241, 1]                              
========================================================================================================================
```
<!-- /example -->

### Example 5

Ragged keys use the entries both have.

<!-- example: kindle/reference/catalog/corr_5.cpp -->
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
  std::cout << data.corr() << "\n";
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
x                        | Series       | Series[float64]  | 2       | [1, 0.981980506062]                              
y                        | Series       | Series[float64]  | 2       | [0.981980506062, 1]                              
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/corr_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.corr() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`covar`](covar.md): covariance
- [`corr_with`](corr_with.md): against another catalog

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="copy.html">
    <span class="label">Previous</span>
    <span class="title">copy</span>
  </a>
  <a class="next-link" href="corr_with.html">
    <span class="label">Next</span>
    <span class="title">corr_with</span>
  </a>
</div>

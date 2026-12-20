<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7931eedf446d -->

# Catalog::distinct

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::distinct(DistinctOptions options = {}) const
```

## What It Does

Keeps the distinct values of each key, in the order first seen. Each key is treated on its own, so the keys can end up with different lengths; to remove repeated rows use `drop_duplicates`.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `dropnull` (default true) leaves missing values out; false keeps one missing value as a value of its own. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Each key keeps its distinct values, in first-seen order.

<!-- example: kindle/reference/catalog/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"n", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, n]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Tema, Ho]                                
n                        | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

Missing values are left out by default.

<!-- example: kindle/reference/catalog/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 2       | [1, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false, a missing value counts as a value.

<!-- example: kindle/reference/catalog/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.distinct(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 3       | [1, NULL, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

Keys end up with their own lengths: `score` repeats 1, `visits` does not.

<!-- example: kindle/reference/catalog/distinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [3, 1, 4]                                        
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/distinct_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`drop_duplicates`](drop_duplicates.md): remove repeated rows
- [`duplicated`](duplicated.md): mark the repeats
- [`ndistinct`](ndistinct.md): count the distinct values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="display.html">
    <span class="label">Previous</span>
    <span class="title">display</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>

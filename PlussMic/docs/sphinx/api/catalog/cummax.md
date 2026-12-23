<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 10c1492832a0 -->

# Catalog::cummax

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::cummax(bool skip_nulls = true) const
```

## What It Does

Gives the running maximum down each key, so that each entry holds the result for itself and every entry before it.

## Parameters

| Parameter | Meaning |
|---|---|
| `skip_nulls` | True (default) leaves missing values out of the running value, and their own place stays missing; false makes every entry from the first missing one onward missing. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The running maximum down each key.

<!-- example: kindle/reference/catalog/cummax_1.cpp -->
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
  std::cout << data.cummax() << "\n";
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
score                    | Series       | Series[float64]  | 4       | [3, 3, 4, 4]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value is skipped, and its place stays missing.

<!-- example: kindle/reference/catalog/cummax_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.cummax() << "\n";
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
x                        | Series       | Series[float64]  | 4       | [3, NULL, 4, 4]                                  
========================================================================================================================
```
<!-- /example -->

### Example 3

With `skip_nulls` false, a missing value makes everything after it missing.

<!-- example: kindle/reference/catalog/cummax_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.cummax(false) << "\n";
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
x                        | Series       | Series[float64]  | 4       | [3, NULL, NULL, NULL]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged catalog keeps each key's length.

<!-- example: kindle/reference/catalog/cummax_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"b", Stream(pluss::make_series({2.0, 2.0}))},
  });
  std::cout << data.cummax() << "\n";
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
a                        | Series       | Series[float64]  | 4       | [3, 3, 4, 4]                                     
b                        | Series       | Series[float64]  | 2       | [2, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/cummax_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.cummax() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cummax: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cummax: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): a different running value
- [`cummin`](cummin.md): a different running value
- [`scan`](scan.md): any running statistic

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmin.html">
    <span class="label">Previous</span>
    <span class="title">csmin</span>
  </a>
  <a class="next-link" href="cummin.html">
    <span class="label">Next</span>
    <span class="title">cummin</span>
  </a>
</div>

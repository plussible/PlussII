<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1c0dabbd4e4c -->

# Catalog::percentiles

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::percentiles(pluss::msharp::RangeView::Double points = {0.25, 0.5, 0.75}, std::int64_t min_count = 1) const
```

## What It Does

Gives the values below which given shares of each key fall, interpolating between neighbours. Use it for quartiles, deciles and the like.

## Parameters

| Parameter | Meaning |
|---|---|
| `points` | Fractions from 0 to 1; default 0.25, 0.5 and 0.75. |
| `min_count` | How many values a key needs for a result; default 1. |

## Returns

A new `Catalog` with one entry per point for each key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The quartiles of each key.

<!-- example: kindle/reference/catalog/percentiles_1.cpp -->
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
  std::cout << data.percentiles() << "\n";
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
score                    | Series       | Series[float64]  | 3       | [1.75, 2.5, 3.25]                                
visits                   | Series       | Series[float64]  | 3       | [17.5, 25, 32.5]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Chosen points, as fractions from 0 to 1.

<!-- example: kindle/reference/catalog/percentiles_2.cpp -->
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
  std::cout << data.percentiles({0.1, 0.9}) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [1.3, 3.7]                                       
visits                   | Series       | Series[float64]  | 2       | [13, 37]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

`min_count` is how many values a key needs; with fewer, its results are missing.

<!-- example: kindle/reference/catalog/percentiles_3.cpp -->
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
  std::cout << data.percentiles({0.5}, 5) << "\n";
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
score                    | Series       | Series[float64]  | 1       | [NULL]                                           
visits                   | Series       | Series[float64]  | 1       | [NULL]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing value is left out.

<!-- example: kindle/reference/catalog/percentiles_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.percentiles({0.5}) << "\n";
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
score                    | Series       | Series[float64]  | 1       | [3]                                              
visits                   | Series       | Series[float64]  | 1       | [25]                                             
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a point must lie between 0 and 1.

<!-- example: kindle/reference/catalog/percentiles_5.cpp -->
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
  try {
    std::cout << data.percentiles({1.5}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Catalog::percentiles: points must be in [0, 1]
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/percentiles_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.percentiles() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`describe`](describe.md): a summary table
- [`median`](median.md): the 50th percentile

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="payloads.html">
    <span class="label">Previous</span>
    <span class="title">payloads</span>
  </a>
  <a class="next-link" href="pivot.html">
    <span class="label">Next</span>
    <span class="title">pivot</span>
  </a>
</div>

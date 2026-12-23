<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8da8056a8d0f -->

# Catalog::describe

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::describe() const
```

## What It Does

Summarises every numeric key in one table: the count, mean, spread and quantiles, one row per statistic.

## Parameters

None.

## Returns

A new `Catalog` with one entry per statistic for each numeric key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The usual statistics of every numeric key; one key printed whole shows the rows.

<!-- example: kindle/reference/catalog/describe_1.cpp -->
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
  std::cout << data.describe().keys("score").to_string() << "\n";
  return 0;
}
```

Output

```text
count  4
 mean  2.5
  std  1.290994449
  min  1
  25%  1.75
  50%  2.5
  75%  3.25
  max  4
Name: score, ptype: Series
```
<!-- /example -->

### Example 2

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/describe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 8       | [4, 2.25, 0.957427107756, ..., 3]                
========================================================================================================================
```
<!-- /example -->

### Example 3

Missing values are not counted.

<!-- example: kindle/reference/catalog/describe_3.cpp -->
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
  std::cout << data.describe() << "\n";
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
score                    | Series       | Series[float64]  | 8       | [3, 3, 1, ..., 4]                                
visits                   | Series       | Series[float64]  | 8       | [4, 25, 12.9099444874, ..., 40]                  
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged catalog: each key is described from its own values.

<!-- example: kindle/reference/catalog/describe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.describe() << "\n";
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
score                    | Series       | Series[float64]  | 8       | [4, 2.5, 1.29099444874, ..., 4]                  
visits                   | Series       | Series[float64]  | 8       | [2, 15, 7.07106781187, ..., 20]                  
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/describe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.describe() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "describe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
describe: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`percentiles`](percentiles.md): chosen quantiles
- [`mean`](mean.md): one statistic

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="derive.html">
    <span class="label">Previous</span>
    <span class="title">derive</span>
  </a>
  <a class="next-link" href="display.html">
    <span class="label">Next</span>
    <span class="title">display</span>
  </a>
</div>

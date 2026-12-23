<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8c6210ec84e9 -->

# Catalog::reduce

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::reduce(std::initializer_list<std::string_view> ops, const CatalogReduceOptions& options = {}) const
pluss::kindle::Catalog pluss::kindle::Catalog::reduce(const std::vector<std::string>& ops, const CatalogReduceOptions& options = {}) const
```

## What It Does

Computes several reductions across the keys in one pass. Each statistic becomes one key of the result, named after it, with one entry per position.

## Parameters

| Parameter | Meaning |
|---|---|
| `ops` | The statistics, in order: `sum`, `mean`, `min`, `max`, `var`, `std` or `count`. |
| `options` | The reduction options as for [`Catalog::sum`](sum.md); the axis is ignored, since the reduction is always across keys. |

## Returns

A new `Catalog` with one key for each statistic, in the order given.

## Errors

Raises `pluss::Error` for an unknown statistic, when `label` alignment or `fill_scalar` is asked for (use the single reductions), and when the catalog was declared without a value.

## Practical Examples

### Example 1

Several statistics at once, across the keys at every entry.

<!-- example: kindle/reference/catalog/reduce_1.cpp -->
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
  std::cout << data.reduce({"sum", "mean", "max"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [sum, mean, max]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
sum                      | Series       | Series[float64]  | 4       | [13, 21, 34, 42]                                 
mean                     | Series       | Series[float64]  | 4       | [6.5, 10.5, 17, 21]                              
max                      | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

The same, with a vector of names.

<!-- example: kindle/reference/catalog/reduce_2.cpp -->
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
  const std::vector<std::string> ops = {"min", "std"};
  std::cout << data.reduce(ops) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [min, std]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
min                      | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
std                      | Series       | Series[float64]  | 4       | [4.94974746831, 13.4350288425, 18.3847763109, 26~
========================================================================================================================
```
<!-- /example -->

### Example 3

`count` gives how many keys contribute at each entry.

<!-- example: kindle/reference/catalog/reduce_3.cpp -->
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
  std::cout << data.reduce({"count", "sum"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [count, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
count                    | Series       | Series[float64]  | 4       | [2, 2, 1, 1]                                     
sum                      | Series       | Series[float64]  | 4       | [13, 21, 4, 2]                                   
========================================================================================================================
```
<!-- /example -->

### Example 4

Options apply to every statistic.

<!-- example: kindle/reference/catalog/reduce_4.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.skipnull = false;
  std::cout << data.reduce({"sum", "count"}, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [sum, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
sum                      | Series       | Series[float64]  | 4       | [13, NULL, 34, 42]                               
count                    | Series       | Series[float64]  | 4       | [2, 1, 2, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an unknown statistic is refused.

<!-- example: kindle/reference/catalog/reduce_5.cpp -->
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
    std::cout << data.reduce({"mode"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reduce: Catalog::reduce: unknown reduction 'mode' (use sum, mean, min, max, var, std, count)
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/reduce_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.reduce({"sum"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reduce: Catalog::reduce: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): one statistic
- [`aggregate`](aggregate.md): named summaries of one key each

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rdiv.html">
    <span class="label">Previous</span>
    <span class="title">rdiv</span>
  </a>
  <a class="next-link" href="rename.html">
    <span class="label">Next</span>
    <span class="title">rename</span>
  </a>
</div>

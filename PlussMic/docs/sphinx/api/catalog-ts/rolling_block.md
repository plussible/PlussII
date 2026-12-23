<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f5a4b3434b0b -->
# CatalogTimeSeriesAccessor::rolling_block

[Back to CatalogTimeSeriesAccessor API Reference](../../catalog_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogTimeSeriesAccessor::rolling_block(pluss::RangeView<std::int64_t> windows, const pluss::table::TsRollingBlockOptions& options = {}) const
```

## What It Does

Computes a set of trailing-window statistics for several window widths in one call: one column for each statistic, width and stream. Use [`rolling`](rolling.md) when you want one statistic at one width; use this to build a block of features to compare or to feed a model.

## Parameters

| Parameter | Meaning |
|---|---|
| `windows` | The window widths, in positions, such as `{2, 3}`. Each width adds its own set of columns. |
| `options` | Which statistics to compute and how many values a window needs, listed below. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `include_mean` | `bool` | `true` | Adds `roll_mean_w<n>`. |
| `include_std` | `bool` | `true` | Adds `roll_std_w<n>`, the sample standard deviation. |
| `include_min` | `bool` | `false` | Adds `roll_min_w<n>`. |
| `include_max` | `bool` | `false` | Adds `roll_max_w<n>`. |
| `include_sum` | `bool` | `false` | Adds `roll_sum_w<n>`. |
| `include_var` | `bool` | `false` | Adds `roll_var_w<n>`, the sample variance. |
| `min_periods` | `std::int64_t` | `1` | The fewest values a window needs. Raise it to leave the first positions missing instead of reporting a shorter window. |

## Returns

`pluss::kindle::Catalog`, with the positions of the input. A window holding one value has a standard deviation and variance of `NaN` (0 divided by 0). A window holding fewer than `min_periods` values is missing.

## Errors

Raises `pluss::Error` when `windows` is empty.

## Practical Examples

### Example 1

Several windows at once: each gets a mean and a standard deviation column.

<!-- example: kindle/reference/catalog_ts/rolling_block_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))});
  std::cout << ct.ts().rolling_block({2, 3}).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [load_roll_mean_w2, load_roll_std_w2, load_roll_mean_w3, load_roll_std_w3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load_roll_mean_w2        | Series       | Series[float64]  | 4       | [10, 15, 25, 35]                                 
load_roll_std_w2         | Series       | Series[float64]  | 4       | [NaN, 7.07106781187, 7.07106781187, 7.0710678118~
load_roll_mean_w3        | Series       | Series[float64]  | 4       | [10, 15, 20, 30]                                 
load_roll_std_w3         | Series       | Series[float64]  | 4       | [NaN, 7.07106781187, 10, 10]                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Every option that adds a column turned on, and the two default columns turned off.

<!-- example: kindle/reference/catalog_ts/rolling_block_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))});
  pluss::table::TsRollingBlockOptions options;
  options.include_mean = false;
  options.include_std = false;
  options.include_min = true;
  options.include_max = true;
  options.include_sum = true;
  options.include_var = true;
  std::cout << ct.ts().rolling_block({3}, options).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [load_roll_min_w3, load_roll_max_w3, load_roll_sum_w3, load_roll_var_w3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load_roll_min_w3         | Series       | Series[float64]  | 4       | [10, 10, 10, 15]                                 
load_roll_max_w3         | Series       | Series[float64]  | 4       | [10, 20, 20, 30]                                 
load_roll_sum_w3         | Series       | Series[float64]  | 4       | [10, 30, 45, 65]                                 
load_roll_var_w3         | Series       | Series[float64]  | 4       | [NaN, 50, 25, 58.3333333333]                     
========================================================================================================================
```
<!-- /example -->

### Example 3

`min_periods` asks for a fewest number of values before a window reports.

<!-- example: kindle/reference/catalog_ts/rolling_block_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))});
  pluss::table::TsRollingBlockOptions options;
  options.include_std = false;
  options.min_periods = 3;
  std::cout << ct.ts().rolling_block({3}, options).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [load_roll_mean_w3]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load_roll_mean_w3        | Series       | Series[float64]  | 4       | [NULL, NULL, 20, 30]                             
========================================================================================================================
```
<!-- /example -->

### Example 4

A catalog of two streams gets its columns for each of them.

<!-- example: kindle/reference/catalog_ts/rolling_block_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0})),
                           "price"_k = Stream(pluss::make_series({5.0, 7.0, 6.0}))});
  pluss::table::TsRollingBlockOptions options;
  options.include_std = false;
  std::cout << ct.ts().rolling_block({2}, options).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [load_roll_mean_w2, price_roll_mean_w2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load_roll_mean_w2        | Series       | Series[float64]  | 3       | [10, 15, 25]                                     
price_roll_mean_w2       | Series       | Series[float64]  | 3       | [5, 6, 6.5]                                      
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: there must be at least one window.

<!-- example: kindle/reference/catalog_ts/rolling_block_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0}))});
  try {
    std::cout << ct.ts().rolling_block({}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrameTsAccessor::rolling_block: expected at least one window
```
<!-- /example -->

## See Also

- [`rolling`](rolling.md): one statistic at one width.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rolling.html">
    <span class="label">Previous</span>
    <span class="title">rolling</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>

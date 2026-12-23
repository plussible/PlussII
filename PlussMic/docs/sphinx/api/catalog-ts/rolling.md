<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e7acbdb4f5c5 -->

# CatalogTimeSeriesAccessor::rolling

[Back to CatalogTimeSeriesAccessor API Reference](../../catalog_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogTimeSeriesAccessor::rolling(std::int64_t window, pluss::table::WindowStatistic statistic = pluss::table::WindowStatistic::Mean, const pluss::table::WindowOptions& options = {}) const
pluss::kindle::Catalog pluss::kindle::CatalogTimeSeriesAccessor::rolling(std::string_view duration, pluss::table::WindowStatistic statistic = pluss::table::WindowStatistic::Mean, const pluss::table::StatisticOptions& options = {}, pluss::table::WindowClosure closure = pluss::table::WindowClosure::Right) const
pluss::kindle::Catalog pluss::kindle::CatalogTimeSeriesAccessor::rolling(pluss::msharp::RangeView::Of<pluss::table::DataFrame::WindowSpec> specs, bool keep_input = true) const
```

## What It Does

Computes a statistic over a trailing window that ends at each entry, for every key. The window is a count of entries, or (with duration text) a span of time, or you give a list of specs that name the key, the statistic and the window of each result. Until a full window is available the window is whatever has arrived, and a result is missing when fewer than `min_count` present values are in the window.

## Parameters

| Parameter | Meaning |
|---|---|
| `window`, `duration` | The window size in records (positive, `window`), or the window span as duration text such as `"2D"` (`duration`); the span form needs a time axis. |
| `statistic` | A `pluss::table::WindowStatistic`: `Sum`, `Mean` (default), `Minimum`, `Maximum`, `Var`, `Std`, `Sem`, `Skew` or `Kurtosis`. |
| `options` | A `WindowOptions` (count form) or `StatisticOptions` (duration form); fields below. |
| `closure` | For the duration form: which ends of the span count, `Right` (default), `Left`, `Both` or `Neither`. |
| `specs` | One `DataFrame::WindowSpec` for each result: its `output` name, the `feature` (key) read, the `op` (`RollingSum`, `RollingMean`, `RollingMin` or `RollingMax`), the `window` size and `min_periods`. |
| `keep_input` | With specs: true (default) keeps the keys that no spec names; false leaves them out. |

### WindowOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `min_count` | `std::int64_t` | `1` | Fewest present values a window needs to give a result; below it the result is missing. |
| `ddof` | `std::int64_t` | `1` | Divisor offset for `Var`, `Std` and `Sem`: 1 divides by n-1, 0 by n. |
| `centered` | `bool` | `false` | True centres the window on the record instead of ending it there (count form only). |
| `closure` | `WindowClosure` | `Right` | `Right`, `Left`, `Both`, `Neither`: which ends of the window are included (count form only). |

## Returns

A `Catalog` of the same shape holding the window statistic of each key; with specs, a key for each spec named by its `output`, and with `keep_input` the other keys as they were.

## Errors

Raises `pluss::Error` when the window is not positive, when a key is not numeric, when a spec names a key that does not exist, and when the catalog was declared without a value.

## Practical Examples

### Example 1

A trailing mean over two entries; the first entry has only itself in its window.

<!-- example: kindle/reference/catalog_ts/rolling_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  std::cout << data.ts().rolling(2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [load, cost]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load                     | Series       | Series[float64]  | 4       | [10, 15, 17.5, 22.5]                             
cost                     | Series       | Series[float64]  | 4       | [1, 1.5, 3, 6]                                   
========================================================================================================================
```
<!-- /example -->

### Example 2

Another statistic: the standard deviation, which is NaN where the window holds one value.

<!-- example: kindle/reference/catalog_ts/rolling_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Std) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [load, cost]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load                     | Series       | Series[float64]  | 4       | [NaN, 7.07106781187, 3.53553390593, 10.606601717~
cost                     | Series       | Series[float64]  | 4       | [NaN, 0.707106781187, 1.41421356237, 2.828427124~
========================================================================================================================
```
<!-- /example -->

### Example 3

A centred window straddles each entry instead of ending at it.

<!-- example: kindle/reference/catalog_ts/rolling_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Mean, pluss::table::WindowOptions{.centered = true}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [load, cost]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load                     | Series       | Series[float64]  | 4       | [15, 15, 21.6666666667, 22.5]                    
cost                     | Series       | Series[float64]  | 4       | [1.5, 2.33333333333, 4.66666666667, 6]           
========================================================================================================================
```
<!-- /example -->

### Example 4

`min_count` equal to the window asks for full windows only.

<!-- example: kindle/reference/catalog_ts/rolling_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Sum, pluss::table::WindowOptions{.min_count = 3}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [load, cost]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load                     | Series       | Series[float64]  | 4       | [NULL, NULL, 45, 65]                             
cost                     | Series       | Series[float64]  | 4       | [NULL, NULL, 7, 14]                              
========================================================================================================================
```
<!-- /example -->

### Example 5

A window given as a span of time sums what falls inside the last two days.

<!-- example: kindle/reference/catalog_ts/rolling_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"})))}});
  std::cout << data.ts().rolling("2D", pluss::table::WindowStatistic::Sum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [load]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load                     | Series       | Series[float64]  | 4       | [1, 3, 5, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

Specs name the key, the statistic and the window of each result; the other keys are kept.

<!-- example: kindle/reference/catalog_ts/rolling_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  const std::vector<pluss::table::DataFrame::WindowSpec> specs = {{"load_sum", "load", pluss::table::ShelfWindowOp::RollingSum, 2, 1}};
  std::cout << data.ts().rolling(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [load, cost, load_sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load                     | Series       | Series[float64]  | 4       | [10, 20, 15, 30]                                 
cost                     | Series       | Series[float64]  | 4       | [1, 2, 4, 8]                                     
load_sum                 | Series       | Series[float64]  | 4       | [10, 30, 35, 45]                                 
========================================================================================================================
```
<!-- /example -->

### Example 7

With `keep_input` false only the results are kept.

<!-- example: kindle/reference/catalog_ts/rolling_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  const std::vector<pluss::table::DataFrame::WindowSpec> specs = {{"load_max", "load", pluss::table::ShelfWindowOp::RollingMax, 3, 1}};
  std::cout << data.ts().rolling(specs, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [load_max]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
load_max                 | Series       | Series[float64]  | 4       | [10, 20, 20, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 8

A window that is not positive raises.

<!-- example: kindle/reference/catalog_ts/rolling_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  try {
    std::cout << data.ts().rolling(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rolling: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rolling: Shelf::moving: window must be > 0
```
<!-- /example -->

## See Also

- [`StreamTimeSeriesAccessor::rolling`](../stream-ts/rolling.md): the same for one stream.
- [`ArchiveTimeSeriesAccessor::rolling`](../archive-ts/rolling.md): the same for every catalog of an archive.

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e5007332bc2c -->

# Catalog::ts

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::CatalogTimeSeriesAccessor pluss::kindle::Catalog::ts() const
pluss::kindle::CatalogTimeSeriesAccessor pluss::kindle::Catalog::ts(const pluss::kindle::CatalogTsOptions& options) const
```

## What It Does

Starts time-series work on the numeric keys: differences, lags, returns, rolling windows and more. Keys that are not numbers are left out. The methods of the accessor are listed in its own reference.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `axis` names the key that holds the time axis, `group` the key to group by and `anchor` the key that anchors the rows. |

## Returns

A `CatalogTimeSeriesAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Differences between neighbouring entries; keys that are not numbers are left out.

<!-- example: kindle/reference/catalog/ts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.ts().diff() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [NULL, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

Shift entries down by a number of positions.

<!-- example: kindle/reference/catalog/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.keys({"v"}).ts().lag(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [NULL, 1, 2, 4]                                  
========================================================================================================================
```
<!-- /example -->

### Example 3

Relative change between neighbouring entries.

<!-- example: kindle/reference/catalog/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.keys({"v"}).ts().returns() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [NULL, 1, 1, 1]                                  
========================================================================================================================
```
<!-- /example -->

### Example 4

A moving average over a window.

<!-- example: kindle/reference/catalog/ts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.keys({"v"}).ts().rolling(2).mean() << "\n";
  return 0;
}
```

Output

```text
v  2.875
ptype: Series
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ts_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.ts().diff() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ts: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keys`](keys.md): select keys
- [`cast`](cast.md): convert kinds

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="truediv.html">
    <span class="label">Previous</span>
    <span class="title">truediv</span>
  </a>
  <a class="next-link" href="unify.html">
    <span class="label">Next</span>
    <span class="title">unify</span>
  </a>
</div>

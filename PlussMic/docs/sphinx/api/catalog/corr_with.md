<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c9b02bbe8401 -->

# Catalog::corr_with

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::corr_with(const pluss::kindle::Catalog& other, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson, std::int64_t min_count = 1) const
pluss::kindle::Catalog pluss::kindle::Catalog::corr_with(pluss::msharp::RangeView::Of<pluss::kindle::Catalog> others, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson, std::int64_t min_count = 1) const
```

## What It Does

Correlates each key with the key of the same name in another catalog, or in several.

## Parameters

| Parameter | Meaning |
|---|---|
| `other, others` | The catalog, or catalogs, to correlate with; keys are paired by name. |
| `method` | `Pearson` (default), `Spearman` or `KendallTau`. |
| `min_count` | How many pairs a correlation needs; fewer gives a missing value. Default 1. |

## Returns

A `Stream` with one correlation per shared key for one catalog; for several, a `Catalog` with one stream per other catalog, named `frame_0`, `frame_1` and so on in the order given, as `DataFrame` names them.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Each key of this catalog against the key of the same name in the other.

<!-- example: kindle/reference/catalog/corr_with_1.cpp -->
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
  const auto other = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  std::cout << data.corr_with(other) << "\n";
  return 0;
}
```

Output

```text
a  1
b  -0.5163977795
ptype: Series
```
<!-- /example -->

### Example 2

Rank correlation.

<!-- example: kindle/reference/catalog/corr_with_2.cpp -->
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
  const auto other = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  std::cout << data.corr_with(other, pluss::table::ShelfCorrMethod::Spearman) << "\n";
  return 0;
}
```

Output

```text
a  1
b  -0.316227766
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` is how many pairs are needed for a result.

<!-- example: kindle/reference/catalog/corr_with_3.cpp -->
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
  const auto other = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  std::cout << data.corr_with(other, pluss::table::ShelfCorrMethod::Pearson, 6) << "\n";
  return 0;
}
```

Output

```text
a  NULL
b  NULL
ptype: Series
```
<!-- /example -->

### Example 4

Against several catalogs at once.

<!-- example: kindle/reference/catalog/corr_with_4.cpp -->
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
  const auto other = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  const std::vector<Catalog> others = {other, other};
  std::cout << data.corr_with(others) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [frame_0, frame_1]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
frame_0                  | Series       | Series[float64]  | 2       | [1, -0.516397779494]                             
frame_1                  | Series       | Series[float64]  | 2       | [1, -0.516397779494]                             
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/corr_with_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.corr_with(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr_with: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr`](corr.md): within one catalog
- [`covar`](covar.md): covariance

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr.html">
    <span class="label">Previous</span>
    <span class="title">corr</span>
  </a>
  <a class="next-link" href="count.html">
    <span class="label">Next</span>
    <span class="title">count</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4a2a56c3d889 -->

# CatalogPlotAccessor::scatter_matrix

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter_matrix(pluss::RangeView<std::string_view> keys = {}) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter_matrix(std::initializer_list<std::string_view> keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter_matrix(pluss::RangeView<std::string_view> keys, pluss::table::ScatterMatrixTriangle triangle) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter_matrix(std::initializer_list<std::string_view> keys, pluss::table::ScatterMatrixTriangle triangle) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter_matrix(pluss::RangeView<std::string_view> keys, const pluss::kindle::CatalogScatterMatrixPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter_matrix(std::initializer_list<std::string_view> keys, const pluss::kindle::CatalogScatterMatrixPlotOptions& options) const
```

## What It Does

Draws every pair of the chosen keys as a small scatter chart in a grid.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys drawn; without them every numeric key. |
| `triangle` | Which half of the grid is drawn. |
| `options` | Settings; see the fields below. |

### Fields of `pluss::kindle::CatalogScatterMatrixPlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `align` | ``pluss::kindle::CatalogPairAlignOptions`` | `PairwiseInner` | How keys of different lengths pair up: `PairwiseInner` pairs each two keys on their own entries, `GlobalInner` uses the entries every key has; `align_by` is `Auto`, `Label` or `Pos`. |
| `matrix` | ``pluss::table::ScatterMatrixPlotOptions`` | `defaults` | Drawing: `corner` draws only one triangle of the grid. |
| `keys` | ``pluss::kindle::KeySelection`` | `all numeric keys` | Which keys are drawn when none are named: `all_keys`, `include_keys`, `exclude_keys`. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up, as for `Catalog::add`; unset uses the catalog's carried policy. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Every numeric key.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  data.plot().scatter_matrix().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 2

Chosen keys.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  data.plot().scatter_matrix({"a", "b"}).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 3

Only one half of the grid.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  data.plot().scatter_matrix({"a", "b", "x"}, pluss::table::ScatterMatrixTriangle::Lower).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 4

The other half, from a vector of keys.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  const std::vector<std::string_view> chosen = {"a", "b", "x"};
  data.plot().scatter_matrix(chosen, pluss::table::ScatterMatrixTriangle::Upper).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 5

Settings, with the keys as a vector.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  const std::vector<std::string_view> ys = {"a", "b"};
  pluss::kindle::CatalogScatterMatrixPlotOptions options;
  options.matrix.corner = true;
  data.plot().scatter_matrix(ys, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 6

Settings, with a braced list.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  pluss::kindle::CatalogScatterMatrixPlotOptions options;
  options.align.align = pluss::kindle::PairAlign::GlobalInner;
  data.plot().scatter_matrix({"a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 7

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  try {
    data.plot().scatter_matrix({"a", "zzz"}).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "scatter_matrix: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scatter_matrix: Catalog::plot().scatter_matrix: unknown key 'zzz'
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/scatter_matrix_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().scatter_matrix().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "scatter_matrix: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scatter_matrix: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scatter.html">
    <span class="label">Previous</span>
    <span class="title">scatter</span>
  </a>
  <a class="next-link" href="step.html">
    <span class="label">Next</span>
    <span class="title">step</span>
  </a>
</div>

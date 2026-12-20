<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4b87d8e66845 -->

# CatalogPlotAccessor::corr_heatmap

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::corr_heatmap(pluss::RangeView<std::string_view> keys = {}) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::corr_heatmap(std::initializer_list<std::string_view> keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::corr_heatmap(pluss::RangeView<std::string_view> keys, const pluss::kindle::CatalogCorrHeatmapPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::corr_heatmap(std::initializer_list<std::string_view> keys, const pluss::kindle::CatalogCorrHeatmapPlotOptions& options) const
```

## What It Does

Draws how strongly each pair of chosen keys moves together, as a coloured grid.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys compared; without them every numeric key. |
| `options` | Settings; see the fields below. |

### Fields of `pluss::kindle::CatalogCorrHeatmapPlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `align` | ``pluss::kindle::CatalogPairAlignOptions`` | `PairwiseInner` | How keys of different lengths pair up: `PairwiseInner` pairs each two keys on their own entries, `GlobalInner` uses the entries every key has; `align_by` is `Auto`, `Label` or `Pos`. |
| `heatmap` | ``pluss::table::CorrHeatmapPlotOptions`` | `defaults` | Drawing: `annotate_levels` writes the value in each cell, `scale_guide` shows the colour scale, `borderless` removes cell borders. |
| `keys` | ``pluss::kindle::KeySelection`` | `all numeric keys` | Which keys are drawn when none are named: `all_keys`, `include_keys`, `exclude_keys`. |
| `method` | ``pluss::table::DataFrame::CorrMethod`` | `Pearson` | The correlation: `Pearson`, `Spearman` or `KendallTau`. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up, as for `Catalog::add`; unset uses the catalog's carried policy. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Every numeric key.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_1.cpp -->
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
  data.plot().corr_heatmap().save_pdf("chart.pdf");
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

<!-- example: kindle/reference/catalog_plot/corr_heatmap_2.cpp -->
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
  data.plot().corr_heatmap({"a", "b"}).save_pdf("chart.pdf");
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

Chosen keys, as a vector, with settings.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_3.cpp -->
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
  pluss::kindle::CatalogCorrHeatmapPlotOptions options;
  options.heatmap.annotate_levels = false;
  options.heatmap.scale_guide = false;
  options.heatmap.borderless = true;
  data.plot().corr_heatmap(ys, options).save_pdf("chart.pdf");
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

Rank correlation.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_4.cpp -->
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
  pluss::kindle::CatalogCorrHeatmapPlotOptions options;
  options.method = pluss::table::DataFrame::CorrMethod::Spearman;
  data.plot().corr_heatmap({"a", "b"}, options).save_pdf("chart.pdf");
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

`KendallTau` correlation.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_5.cpp -->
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
  pluss::kindle::CatalogCorrHeatmapPlotOptions options;
  options.method = pluss::table::DataFrame::CorrMethod::KendallTau;
  data.plot().corr_heatmap({"a", "b"}, options).save_pdf("chart.pdf");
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

Keys of different lengths, paired on the entries all keys have.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0}))},
  });
  pluss::kindle::CatalogCorrHeatmapPlotOptions options;
  options.align.align = pluss::kindle::PairAlign::GlobalInner;
  data.plot().corr_heatmap({"x", "a", "b"}, options).save_pdf("chart.pdf");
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

Keys of different lengths, each pair on its own entries.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0}))},
  });
  pluss::kindle::CatalogCorrHeatmapPlotOptions options;
  options.align.align = pluss::kindle::PairAlign::PairwiseInner;
  data.plot().corr_heatmap({"x", "a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 8

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_8.cpp -->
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
    data.plot().corr_heatmap({"a", "zzz"}).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_heatmap: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr_heatmap: Catalog::plot().corr_heatmap: unknown key 'zzz'
```
<!-- /example -->

### Example 9

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/corr_heatmap_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().corr_heatmap().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_heatmap: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr_heatmap: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bar_stacked.html">
    <span class="label">Previous</span>
    <span class="title">bar_stacked</span>
  </a>
  <a class="next-link" href="density.html">
    <span class="label">Next</span>
    <span class="title">density</span>
  </a>
</div>

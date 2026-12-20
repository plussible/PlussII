<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5e0ae483aa26 -->

# Catalog::plot

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogPlotAccessor pluss::kindle::Catalog::plot() const
CatalogPlotAccessor pluss::kindle::Catalog::plot(const KeySelection& keys) const
CatalogPlotAccessor pluss::kindle::Catalog::plot(const pluss::table::DataFramePlotOptions& options) const
CatalogPlotAccessor pluss::kindle::Catalog::plot(const KeySelection& keys, const pluss::table::DataFramePlotOptions& options) const
```

## What It Does

Starts a chart. `plot()` gives an accessor with one method for each kind of chart; the keys it draws and the settings shared by every chart can be given here.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | Which keys the charts draw by default: `all_keys`, `include_keys`, `exclude_keys`. |
| `options` | Settings shared by every chart: `default_x_feature`, `default_hue_feature`, `default_bins`, tick and label rotation and format, `width`, `height`, `use_tight_layout` and `tight_layout_padding`. |

## Returns

A `CatalogPlotAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Every numeric key.

<!-- example: kindle/reference/catalog/plot_1.cpp -->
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
  data.plot().line().save_pdf("chart.pdf");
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

Only chosen keys.

<!-- example: kindle/reference/catalog/plot_2.cpp -->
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
  pluss::kindle::KeySelection keys;
  keys.include_keys = {"a", "b"};
  data.plot(keys).line().save_pdf("chart.pdf");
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

Settings that apply to every chart: size and tick format.

<!-- example: kindle/reference/catalog/plot_3.cpp -->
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
  pluss::table::DataFramePlotOptions options;
  options.width = 8.0;
  options.height = 4.0;
  options.use_tight_layout = true;
  data.plot(options).line().save_pdf("chart.pdf");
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

Keys and settings together.

<!-- example: kindle/reference/catalog/plot_4.cpp -->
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
  pluss::kindle::KeySelection keys;
  keys.exclude_keys = {"x"};
  pluss::table::DataFramePlotOptions options;
  options.max_labeled_ticks = 6;
  data.plot(keys, options).line().save_pdf("chart.pdf");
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

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/plot_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().line().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="place.html">
    <span class="label">Previous</span>
    <span class="title">place</span>
  </a>
  <a class="next-link" href="plot3d.html">
    <span class="label">Next</span>
    <span class="title">plot3d</span>
  </a>
</div>

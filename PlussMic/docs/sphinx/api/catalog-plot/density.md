<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1b59896164c4 -->

# CatalogPlotAccessor::density

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::density(std::string_view key, std::int64_t points = 128) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::density(std::initializer_list<std::string_view> keys, std::int64_t points = 128) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::density(std::string_view key, const pluss::kindle::CatalogDensityPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::density(pluss::RangeView<std::string_view> keys, const pluss::kindle::CatalogDensityPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::density(std::initializer_list<std::string_view> keys, const pluss::kindle::CatalogDensityPlotOptions& options) const
```

## What It Does

Draws a smooth curve of how the values of each chosen key are spread.

## Parameters

| Parameter | Meaning |
|---|---|
| `key / keys` | The key, or keys, whose values are drawn. |
| `points` | The number of points of the curve. |
| `options` | Settings; see the fields below. |

### Fields of `pluss::kindle::CatalogDensityPlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `points` | ``std::int64_t`` | `128` | Points the curve is computed at. |
| `alpha` | ``double`` | `1.0` | How opaque the drawing is, from 0 to 1. |
| `line_width` | ``double`` | `1.5` | Thickness of the lines and outlines. |
| `keys` | ``pluss::kindle::KeySelection`` | `all numeric keys` | Which keys are drawn when none are named: `all_keys`, `include_keys`, `exclude_keys`. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, or when the catalog was declared without a value.

## Practical Examples

### Example 1

One key.

<!-- example: kindle/reference/catalog_plot/density_1.cpp -->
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
  data.plot().density("a").save_pdf("chart.pdf");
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

One key with a chosen number of points of the curve.

<!-- example: kindle/reference/catalog_plot/density_2.cpp -->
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
  data.plot().density("a", 32).save_pdf("chart.pdf");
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

Several keys, as a braced list.

<!-- example: kindle/reference/catalog_plot/density_3.cpp -->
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
  data.plot().density({"a", "b"}).save_pdf("chart.pdf");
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

Several keys with a chosen number of points of the curve.

<!-- example: kindle/reference/catalog_plot/density_4.cpp -->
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
  data.plot().density({"a", "b"}, 32).save_pdf("chart.pdf");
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

One key with settings.

<!-- example: kindle/reference/catalog_plot/density_5.cpp -->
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
  pluss::kindle::CatalogDensityPlotOptions options;
  options.points = 64;
  options.alpha = 0.6;
  options.line_width = 2.0;
  data.plot().density("a", options).save_pdf("chart.pdf");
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

Several keys with settings: a vector.

<!-- example: kindle/reference/catalog_plot/density_6.cpp -->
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
  pluss::kindle::CatalogDensityPlotOptions options;
  options.alpha = 0.5;
  data.plot().density(ys, options).save_pdf("chart.pdf");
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

Several keys with settings: a braced list.

<!-- example: kindle/reference/catalog_plot/density_7.cpp -->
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
  pluss::kindle::CatalogDensityPlotOptions options;
  options.alpha = 0.5;
  data.plot().density({"a", "b"}, options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/catalog_plot/density_8.cpp -->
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
    data.plot().density("zzz").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "density: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
density: Catalog::plot().density: unknown key 'zzz'
```
<!-- /example -->

### Example 9

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/density_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().density("a").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "density: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
density: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_heatmap.html">
    <span class="label">Previous</span>
    <span class="title">corr_heatmap</span>
  </a>
  <a class="next-link" href="hist.html">
    <span class="label">Next</span>
    <span class="title">hist</span>
  </a>
</div>

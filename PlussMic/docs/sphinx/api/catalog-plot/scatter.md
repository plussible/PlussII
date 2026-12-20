<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3dee26767349 -->

# CatalogPlotAccessor::scatter

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter(std::string_view x_key, std::string_view y_key, std::optional<std::string_view> hue_key = std::nullopt) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter(std::string_view x_key, std::string_view y_key, std::optional<std::string_view> hue_key, const pluss::table::ScatterPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::scatter(std::string_view x_key, std::string_view y_key, std::optional<std::string_view> hue_key, const pluss::kindle::CatalogScatterPlotOptions& options) const
```

## What It Does

Draws one key against another as points, optionally coloured by a third key.

## Parameters

| Parameter | Meaning |
|---|---|
| `x_key / y_key` | The keys drawn along the horizontal and vertical axes. |
| `hue_key` | A key whose values choose the colour of each point; none for one colour. |
| `options` | Drawing settings, or the catalog settings that hold them. |

### Fields of `pluss::kindle::CatalogScatterPlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `align` | ``pluss::kindle::CatalogPairAlignOptions`` | `PairwiseInner` | How the two keys pair up when they differ in length; see `corr_heatmap`. |
| `scatter` | ``pluss::table::ScatterPlotOptions`` | `defaults` | Drawing: `alpha` opacity, `line_width` outline, `fit_line` adds a fitted line, `fit_order` its degree, `fit_ci` its confidence band, `fit_confidence_level` the level of that band. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up, as for `Catalog::add`; unset uses the catalog's carried policy. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Two keys.

<!-- example: kindle/reference/catalog_plot/scatter_1.cpp -->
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
  data.plot().scatter("a", "b").save_pdf("chart.pdf");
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

Coloured by a third key.

<!-- example: kindle/reference/catalog_plot/scatter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 6.0, 9.0}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a", "b"}))},
  });
  data.plot().scatter("x", "y", "kind").save_pdf("chart.pdf");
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

A fitted line with its confidence band.

<!-- example: kindle/reference/catalog_plot/scatter_3.cpp -->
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
  pluss::table::ScatterPlotOptions options;
  options.fit_line = true;
  options.fit_order = 2;
  options.fit_ci = true;
  options.fit_confidence_level = 0.9;
  options.alpha = 0.7;
  data.plot().scatter("a", "b", std::nullopt, options).save_pdf("chart.pdf");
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

The catalog settings: how keys pair up and a ragged policy.

<!-- example: kindle/reference/catalog_plot/scatter_4.cpp -->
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
  pluss::kindle::CatalogScatterPlotOptions options;
  options.align.align = pluss::kindle::PairAlign::GlobalInner;
  options.scatter.fit_line = true;
  data.plot().scatter("a", "b", std::nullopt, options).save_pdf("chart.pdf");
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

A ragged policy that leaves out missing entries.

<!-- example: kindle/reference/catalog_plot/scatter_5.cpp -->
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
  pluss::kindle::CatalogScatterPlotOptions options;
  options.ragged = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Pairwise);
  data.plot().scatter("a", "b", std::nullopt, options).save_pdf("chart.pdf");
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

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot/scatter_6.cpp -->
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
    data.plot().scatter("a", "zzz").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "scatter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scatter: Catalog::plot().scatter: unknown y key 'zzz'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/scatter_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().scatter("a", "b").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "scatter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scatter: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="line.html">
    <span class="label">Previous</span>
    <span class="title">line</span>
  </a>
  <a class="next-link" href="scatter_matrix.html">
    <span class="label">Next</span>
    <span class="title">scatter_matrix</span>
  </a>
</div>

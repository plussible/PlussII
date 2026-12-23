<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d4518beec28a -->

# CatalogPlotAccessor::area_stacked

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked() const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(const pluss::kindle::CatalogAreaStackedPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::string_view x_key, const pluss::kindle::CatalogAreaStackedPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(pluss::RangeView<std::string_view> y_keys, const pluss::kindle::CatalogAreaStackedPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::initializer_list<std::string_view> y_keys, const pluss::kindle::CatalogAreaStackedPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(pluss::RangeView<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::initializer_list<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::string_view x_key, pluss::RangeView<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::string_view x_key, std::initializer_list<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::string_view x_key, pluss::RangeView<std::string_view> y_keys, const pluss::kindle::CatalogAreaStackedPlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::area_stacked(std::string_view x_key, std::initializer_list<std::string_view> y_keys, const pluss::kindle::CatalogAreaStackedPlotOptions& options) const
```

## What It Does

Draws the chosen keys stacked on one another: each entry stacks the values of its keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `x_key` | The key drawn along the horizontal axis; without it, the position of each entry. |
| `y_key / y_keys` | The key, or keys, drawn; without them every numeric key. |
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::kindle::CatalogAreaStackedPlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `alpha` | ``double`` | `0.9` | How opaque the drawing is, from 0 to 1. |
| `line_width` | ``double`` | `1.2` | Thickness of the lines and outlines. |
| `keys` | ``pluss::kindle::KeySelection`` | `all numeric keys` | Which keys are drawn when none are named: `all_keys`, `include_keys`, `exclude_keys`. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up; stacked charts line every key up on one set of rows. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, when keys of different lengths cannot be lined up under the `align` setting, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Every numeric key is drawn against the position.

<!-- example: kindle/reference/catalog_plot/area_stacked_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  data.plot().area_stacked().save_pdf("chart.pdf");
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

Several keys, as a braced list.

<!-- example: kindle/reference/catalog_plot/area_stacked_2.cpp -->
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
  data.plot().area_stacked({"a", "b"}).save_pdf("chart.pdf");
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

Several keys, as a vector.

<!-- example: kindle/reference/catalog_plot/area_stacked_3.cpp -->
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
  data.plot().area_stacked(ys).save_pdf("chart.pdf");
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

Several keys against an x key, as a braced list.

<!-- example: kindle/reference/catalog_plot/area_stacked_4.cpp -->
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
  data.plot().area_stacked("x", {"a", "b"}).save_pdf("chart.pdf");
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

Several keys against an x key, as a vector.

<!-- example: kindle/reference/catalog_plot/area_stacked_5.cpp -->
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
  data.plot().area_stacked("x", ys).save_pdf("chart.pdf");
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

Several keys against an x key, with settings.

<!-- example: kindle/reference/catalog_plot/area_stacked_6.cpp -->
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
  pluss::kindle::CatalogAreaStackedPlotOptions options;
  options.alpha = 0.6;
  data.plot().area_stacked("x", ys, options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/catalog_plot/area_stacked_7.cpp -->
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
  pluss::kindle::CatalogAreaStackedPlotOptions options;
  options.alpha = 0.6;
  data.plot().area_stacked({"a", "b"}, options).save_pdf("chart.pdf");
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

Several keys with settings: a vector.

<!-- example: kindle/reference/catalog_plot/area_stacked_8.cpp -->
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
  pluss::kindle::CatalogAreaStackedPlotOptions options;
  options.alpha = 0.6;
  data.plot().area_stacked(ys, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 9

An x key with settings; the other keys are drawn against it.

<!-- example: kindle/reference/catalog_plot/area_stacked_9.cpp -->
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
  pluss::kindle::CatalogAreaStackedPlotOptions options;
  options.alpha = 0.6;
  data.plot().area_stacked("x", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 10

Settings alone: opacity and thickness.

<!-- example: kindle/reference/catalog_plot/area_stacked_10.cpp -->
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
  pluss::kindle::CatalogAreaStackedPlotOptions options;
  options.alpha = 0.5;
  options.line_width = 3.0;
  data.plot().area_stacked(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 11

Choose the keys through the settings: include, exclude or all.

<!-- example: kindle/reference/catalog_plot/area_stacked_11.cpp -->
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
  pluss::kindle::KeySelection chosen;
  chosen.exclude_keys = {"x"};
  pluss::kindle::CatalogAreaStackedPlotOptions options;
  options.keys = chosen;
  data.plot().area_stacked(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 12

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot/area_stacked_12.cpp -->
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
    data.plot().area_stacked({"zzz"}).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "area_stacked: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
area_stacked: Catalog::plot().area_stacked: unknown key 'zzz'
```
<!-- /example -->

### Example 13

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/area_stacked_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().area_stacked().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "area_stacked: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
area_stacked: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="area.html">
    <span class="label">Previous</span>
    <span class="title">area</span>
  </a>
  <a class="next-link" href="auto_plot.html">
    <span class="label">Next</span>
    <span class="title">auto_plot</span>
  </a>
</div>

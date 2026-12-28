<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1aed04b9aad8 -->

# CatalogPlotAccessor::line

[Back to CatalogPlotAccessor API Reference](../../catalog_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line() const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(const pluss::kindle::CatalogLinePlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, const pluss::kindle::CatalogLinePlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(pluss::RangeView<std::string_view> y_keys, const pluss::kindle::CatalogLinePlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::initializer_list<std::string_view> y_keys, const pluss::kindle::CatalogLinePlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view y_key) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(pluss::RangeView<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::initializer_list<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, std::string_view y_key) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, pluss::RangeView<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, std::initializer_list<std::string_view> y_keys) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, std::string_view y_key, const pluss::kindle::CatalogLinePlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, pluss::RangeView<std::string_view> y_keys, const pluss::kindle::CatalogLinePlotOptions& options) const
pluss::pl::Studio pluss::kindle::CatalogPlotAccessor::line(std::string_view x_key, std::initializer_list<std::string_view> y_keys, const pluss::kindle::CatalogLinePlotOptions& options) const
```

## What It Does

Draws each chosen key as a line.

## Parameters

| Parameter | Meaning |
|---|---|
| `x_key` | The key drawn along the horizontal axis; without it, the position of each entry. |
| `y_key / y_keys` | The key, or keys, drawn; without them every numeric key. |
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::kindle::CatalogLinePlotOptions`

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `alpha` | ``double`` | `1.0` | How opaque the drawing is, from 0 to 1. |
| `line_width` | ``double`` | `1.6` | Thickness of the lines and outlines. |
| `x_limit_method` | ``std::optional<pluss::pl::LimitMethod>`` | `pluss::pl::LimitMethod::Padded` | How the x-axis fits the data: `Padded` leaves a small margin, `Tight` ends at the first and last value, `TickAligned` rounds out to the tick boundaries. |
| `y_limit_method` | ``std::optional<pluss::pl::LimitMethod>`` | `Padded` | The vertical range: `TickAligned`, `Tight` or `Padded`. |
| `align` | ``pluss::table::XYAlignOptions`` | `Strict` | How keys of different lengths are paired with the x values. `mode` is `Strict` (the lengths must match), `Inner` (only positions both have) or `PadScalar` (the shorter key is padded with `pad_scalar`); `align_by` is `Auto`, `Label` or `Pos`. |
| `keys` | ``pluss::kindle::KeySelection`` | `all numeric keys` | Which keys are drawn when none are named: `all_keys`, `include_keys`, `exclude_keys`. |
| `ragged` | ``std::optional<pluss::mic::Policy::Ragged>`` | `none` | How keys of different lengths line up, as for `Catalog::add`; unset uses the catalog's carried policy. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when a named key does not exist or is not made of numbers, when keys of different lengths cannot be lined up under the `align` setting, or when the catalog was declared without a value.

## Practical Examples

### Example 1

Every numeric key is drawn against the position.

<!-- example: kindle/reference/catalog_plot/line_1.cpp -->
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

One key against the position.

<!-- example: kindle/reference/catalog_plot/line_2.cpp -->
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
  data.plot().line("a").save_pdf("chart.pdf");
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

One key against another key.

<!-- example: kindle/reference/catalog_plot/line_3.cpp -->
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
  data.plot().line("x", "a").save_pdf("chart.pdf");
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

One key against another key, with settings.

<!-- example: kindle/reference/catalog_plot/line_4.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.alpha = 0.6;
  data.plot().line("x", "a", options).save_pdf("chart.pdf");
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

Several keys, as a braced list.

<!-- example: kindle/reference/catalog_plot/line_5.cpp -->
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
  data.plot().line({"a", "b"}).save_pdf("chart.pdf");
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

Several keys, as a vector.

<!-- example: kindle/reference/catalog_plot/line_6.cpp -->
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
  data.plot().line(ys).save_pdf("chart.pdf");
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

Several keys against an x key, as a braced list.

<!-- example: kindle/reference/catalog_plot/line_7.cpp -->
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
  data.plot().line("x", {"a", "b"}).save_pdf("chart.pdf");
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

Several keys against an x key, as a vector.

<!-- example: kindle/reference/catalog_plot/line_8.cpp -->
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
  data.plot().line("x", ys).save_pdf("chart.pdf");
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

Several keys against an x key, with settings.

<!-- example: kindle/reference/catalog_plot/line_9.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.alpha = 0.6;
  data.plot().line("x", ys, options).save_pdf("chart.pdf");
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

Several keys with settings: a braced list.

<!-- example: kindle/reference/catalog_plot/line_10.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.alpha = 0.6;
  data.plot().line({"a", "b"}, options).save_pdf("chart.pdf");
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

Several keys with settings: a vector.

<!-- example: kindle/reference/catalog_plot/line_11.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.alpha = 0.6;
  data.plot().line(ys, options).save_pdf("chart.pdf");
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

An x key with settings; the other keys are drawn against it.

<!-- example: kindle/reference/catalog_plot/line_12.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.alpha = 0.6;
  data.plot().line("x", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 13

Settings alone: opacity and thickness.

<!-- example: kindle/reference/catalog_plot/line_13.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.alpha = 0.5;
  options.line_width = 3.0;
  data.plot().line(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 14

Choose the keys through the settings: include, exclude or all.

<!-- example: kindle/reference/catalog_plot/line_14.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.keys = chosen;
  data.plot().line(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 15

The vertical range: `Tight` fits the data, `TickAligned` ends on tick marks, `Padded` adds room. Each shown in turn.

<!-- example: kindle/reference/catalog_plot/line_15.cpp -->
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
  const std::vector<std::pair<std::string, pluss::pl::LimitMethod>> methods = {{"tight", pluss::pl::LimitMethod::Tight}, {"tick_aligned", pluss::pl::LimitMethod::TickAligned}, {"padded", pluss::pl::LimitMethod::Padded}};
  for (const auto& [name, method] : methods) {
    pluss::kindle::CatalogLinePlotOptions options;
    options.y_limit_method = method;
    data.plot().line("a", options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
```

Output

```text
saved tight.pdf
saved tick_aligned.pdf
saved padded.pdf
```
<!-- /example -->

### Example 16

Keys of different lengths: `Inner` keeps the positions both have.

<!-- example: kindle/reference/catalog_plot/line_16.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.align.mode = pluss::table::XYAlignMode::Inner;
  data.plot().line("x", {"a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 17

`PadScalar` pads the shorter key with a chosen number.

<!-- example: kindle/reference/catalog_plot/line_17.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.align.mode = pluss::table::XYAlignMode::PadScalar;
  options.align.pad_scalar = 0.0;
  data.plot().line("x", {"a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 18

An error: with the default `Strict` alignment, keys of different lengths are refused.

<!-- example: kindle/reference/catalog_plot/line_18.cpp -->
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
  try {
    data.plot().line("x", {"a", "b"}).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "strict: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
strict: Catalog::plot().line: key 'b' lacks rows the others have (domain Exact)
```
<!-- /example -->

### Example 19

`align_by` chooses how entries are paired: by `Label`, by `Pos`ition or `Auto`.

<!-- example: kindle/reference/catalog_plot/line_19.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.align.mode = pluss::table::XYAlignMode::Inner;
  options.align.align_by = pluss::table::XYAlignBy::Pos;
  data.plot().line("x", {"a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 20

A ragged policy decides how keys of different lengths line up; here the missing entries are left out.

<!-- example: kindle/reference/catalog_plot/line_20.cpp -->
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
  pluss::kindle::CatalogLinePlotOptions options;
  options.ragged = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Pairwise);
  data.plot().line("x", {"a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
```

Output

```text
saved chart.pdf
```
<!-- /example -->

### Example 21

An error: a key must exist.

<!-- example: kindle/reference/catalog_plot/line_21.cpp -->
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
    data.plot().line("zzz").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
line: Catalog::plot().line: unknown key 'zzz'
```
<!-- /example -->

### Example 22

An error: a catalog declared without a value cannot be drawn.

<!-- example: kindle/reference/catalog_plot/line_22.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    none.plot().line().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
line: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 23

The x-axis fit of a catalog `line` for every value: the defaults, then `x_limit_method` and `y_limit_method` set to each value.

<!-- example: kindle/reference/catalog_plot/line_23.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <string>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

namespace {
std::string name_of(pluss::pl::LimitMethod method) {
  switch (method) {
    case pluss::pl::LimitMethod::Tight: return "Tight";
    case pluss::pl::LimitMethod::Padded: return "Padded";
    case pluss::pl::LimitMethod::TickAligned: return "TickAligned";
  }
  return "?";
}
}  // namespace

int main() {
  const auto data = Catalog({
      {"hour",  Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"level", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0}))},
  });

  const auto plain = data.plot().line("hour", "level");
  std::cout << "default: x " << name_of(plain.panes().front().x_axis().limit_method)
            << ", y " << name_of(plain.panes().front().y_axis().limit_method) << "\n";

  for (const auto method : {pluss::pl::LimitMethod::Tight, pluss::pl::LimitMethod::TickAligned, pluss::pl::LimitMethod::Padded}) {
    pluss::kindle::CatalogLinePlotOptions options;
    options.x_limit_method = method;
    options.y_limit_method = method;
    const auto chart = data.plot().line("hour", "level", options);
    std::cout << name_of(method) << ": x " << name_of(chart.panes().front().x_axis().limit_method)
              << ", y " << name_of(chart.panes().front().y_axis().limit_method) << "\n";
  }
  return 0;
}
```

Output

```text
default: x Padded, y Padded
Tight: x Tight, y Tight
TickAligned: x TickAligned, y TickAligned
Padded: x Padded, y Padded
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hist.html">
    <span class="label">Previous</span>
    <span class="title">hist</span>
  </a>
  <a class="next-link" href="scatter.html">
    <span class="label">Next</span>
    <span class="title">scatter</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b4fd40c6df6 -->

# StreamPlotAccessor::area

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::area() const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::area(const pluss::kindle::Stream& x) const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::area(const pluss::table::AreaPlotOptions& options) const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::area(const pluss::kindle::Stream& x, const pluss::table::AreaPlotOptions& options) const
```

## What It Does

Draws the values as a line with the region under it filled.

## Parameters

| Parameter | Meaning |
|---|---|
| `x` | Horizontal positions, one per value; without it the positions 0, 1, 2 and so on. |
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::AreaPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `alpha` | `double` | 0.88 | How opaque the drawing is, from 0 to 1. |
| `line_width` | `double` | 1.3 | Thickness of the outlines and lines. |
| `align` | `XYAlignOptions` | default | How `x` and the values are paired. |
| `features` | `FeatureSelection` | empty | Which columns to draw when a table is plotted; a stream has one, so leave it. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when the values are not numbers, when `x` has a different length, or when the stream was declared without a value.

## Practical Examples

### Example 1

Against the positions.

<!-- example: kindle/reference/stream_plot/area_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().area().save_pdf("chart.pdf");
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

Against your own horizontal values.

<!-- example: kindle/reference/stream_plot/area_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}));
  data.plot().area(x).save_pdf("chart.pdf");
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

Settings: opacity and line thickness.

<!-- example: kindle/reference/stream_plot/area_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::AreaPlotOptions options;
  options.alpha = 0.5;
  options.line_width = 3.0;
  data.plot().area(options).save_pdf("chart.pdf");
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

Both together.

<!-- example: kindle/reference/stream_plot/area_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}));
  pluss::table::AreaPlotOptions options;
  options.alpha = 0.5;
  data.plot().area(x, options).save_pdf("chart.pdf");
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

An error: the lengths must match.

<!-- example: kindle/reference/stream_plot/area_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto x = Stream(pluss::make_series({1.0, 2.0}));
  try {
    data.plot().area(x).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "area: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
area: Stream::plot: shelf size mismatch
```
<!-- /example -->

## See Also

- [`line`](line.md): joined points
- [`bar`](bar.md): one bar per value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="act.html">
    <span class="label">Previous</span>
    <span class="title">act</span>
  </a>
  <a class="next-link" href="auto_plot.html">
    <span class="label">Next</span>
    <span class="title">auto_plot</span>
  </a>
</div>

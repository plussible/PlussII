<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 194d390e3240 -->

# StreamPlotAccessor::box

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::box(const pluss::table::BoxPlotOptions& options = {}) const
```

## What It Does

Draws a box chart: the middle half of the values as a box, the median as a line in it, and the rest as whiskers and points.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::BoxPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `alpha` | `double` | 0.95 | How opaque the drawing is, from 0 to 1. |
| `line_width` | `double` | 1.1 | Thickness of the outlines and lines. |
| `features` | `FeatureSelection` | empty | Which columns to draw when a table is plotted; a stream has one, so leave it. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when the values are not numbers, or when the stream was declared without a value.

## Practical Examples

### Example 1

The spread of the values.

<!-- example: kindle/reference/stream_plot/box_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().box().save_pdf("chart.pdf");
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

Settings: opacity and line thickness.

<!-- example: kindle/reference/stream_plot/box_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::BoxPlotOptions options;
  options.alpha = 0.6;
  options.line_width = 2.0;
  data.plot().box(options).save_pdf("chart.pdf");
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

An error: text has no spread.

<!-- example: kindle/reference/stream_plot/box_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a"}));
  try {
    data.plot().box().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "box: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
box: Stream::plot().box: feature 'value' is not a numeric Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be drawn.

<!-- example: kindle/reference/stream_plot/box_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.plot().box().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "box: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
box: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`violin`](violin.md): the shape of the spread
- [`hist`](hist.md): counts per interval

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bootstrap.html">
    <span class="label">Previous</span>
    <span class="title">bootstrap</span>
  </a>
  <a class="next-link" href="brief.html">
    <span class="label">Next</span>
    <span class="title">brief</span>
  </a>
</div>

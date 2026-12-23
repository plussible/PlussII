<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ffc40569d201 -->

# StreamPlotAccessor::violin

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::violin(const pluss::table::ViolinPlotOptions& options = {}) const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::violin(const pluss::kindle::Stream& group) const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::violin(const pluss::kindle::Stream& group, const pluss::table::ViolinPlotOptions& options) const
```

## What It Does

Draws the shape of how the values are spread, as a smooth outline; with a grouping stream, one shape per group.

## Parameters

| Parameter | Meaning |
|---|---|
| `group` | The group each value belongs to, one per value. |
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::ViolinPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `alpha` | `double` | 0.92 | How opaque the drawing is, from 0 to 1. |
| `line_width` | `double` | 1.1 | Thickness of the outlines and lines. |
| `width` | `double` | 0.8 | Width given to each shape. |
| `bw_adjust` | `double` | 1.0 | Below 1 follows the data more closely, above 1 smooths more. |
| `cut` | `double` | 2.0 | How far the outline reaches past the extreme values; 0 stops at them. |
| `scale` | `pluss::pl::ViolinScale` | `Area` | How the shapes of groups are sized against each other: `Area`, `Count` or `Width`. |
| `inner` | `pluss::pl::ViolinInner` | `Box` | What is drawn inside: `None`, `Box`, `Quartile`, `Stick` or `Point`. |
| `side` | `pluss::pl::ViolinSide` | `Full` | `Full`, or only the `Left` or `Right` half. |
| `features` | `FeatureSelection` | empty | Which columns to draw when a table is plotted; a stream has one, so leave it. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when the values are not numbers, when `group` has a different length, or when the stream was declared without a value.

## Practical Examples

### Example 1

One shape for all values.

<!-- example: kindle/reference/stream_plot/violin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().violin().save_pdf("chart.pdf");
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

One shape per group.

<!-- example: kindle/reference/stream_plot/violin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto group = Stream(pluss::make_note({"a", "a", "a", "a", "b", "b", "b", "b"}));
  data.plot().violin(group).save_pdf("chart.pdf");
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

Settings of the outline.

<!-- example: kindle/reference/stream_plot/violin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::ViolinPlotOptions options;
  options.width = 0.5;
  options.bw_adjust = 0.5;
  options.cut = 0.0;
  options.scale = pluss::pl::ViolinScale::Width;
  options.inner = pluss::pl::ViolinInner::Quartile;
  options.alpha = 0.6;
  options.line_width = 2.0;
  data.plot().violin(options).save_pdf("chart.pdf");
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

Half shapes per group.

<!-- example: kindle/reference/stream_plot/violin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto group = Stream(pluss::make_note({"a", "a", "a", "a", "b", "b", "b", "b"}));
  pluss::table::ViolinPlotOptions options;
  options.side = pluss::pl::ViolinSide::Left;
  data.plot().violin(group, options).save_pdf("chart.pdf");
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

An error: one group for each value.

<!-- example: kindle/reference/stream_plot/violin_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto group = Stream(pluss::make_note({"a"}));
  try {
    data.plot().violin(group).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "violin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
violin: Stream::plot: shelf size mismatch
```
<!-- /example -->

## See Also

- [`box`](box.md): quartiles only
- [`density`](density.md): the curve on its own

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="step.html">
    <span class="label">Previous</span>
    <span class="title">step</span>
  </a>
</div>

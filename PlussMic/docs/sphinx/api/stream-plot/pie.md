<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 36e58251adfd -->

# StreamPlotAccessor::pie

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::pie() const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::pie(const pluss::table::PiePlotOptions& options) const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::pie(const pluss::kindle::Stream& labels) const
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::pie(const pluss::kindle::Stream& labels, const pluss::table::PiePlotOptions& options) const
```

## What It Does

Draws each positive value as a share of their total. Zero, negative and missing values are left out.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | A name for each value. |
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::PiePlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `show_label` | `bool` | true | Write the name of each slice. |
| `show_percent` | `bool` | true | Write its share in percent. |
| `show_value` | `bool` | false | Write the value itself. |
| `precision` | `int` | 1 | Decimals in the numbers. |
| `separator` | `std::string` | `" | "` | Text between the parts of a label. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` when the values are not usable shares, when `labels` has a different length, or when the stream was declared without a value.

## Practical Examples

### Example 1

Shares without names.

<!-- example: kindle/reference/stream_plot/pie_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({5.0, 3.0, 2.0}));
  const auto labels = Stream(pluss::make_note({"fig", "pear", "plum"}));
  data.plot().pie().save_pdf("chart.pdf");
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

Named shares.

<!-- example: kindle/reference/stream_plot/pie_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({5.0, 3.0, 2.0}));
  const auto labels = Stream(pluss::make_note({"fig", "pear", "plum"}));
  data.plot().pie(labels).save_pdf("chart.pdf");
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

Choose what each label says.

<!-- example: kindle/reference/stream_plot/pie_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({5.0, 3.0, 2.0}));
  const auto labels = Stream(pluss::make_note({"fig", "pear", "plum"}));
  pluss::table::PiePlotOptions options;
  options.show_percent = false;
  options.show_value = true;
  options.precision = 2;
  options.separator = ": ";
  data.plot().pie(labels, options).save_pdf("chart.pdf");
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

Hide the names.

<!-- example: kindle/reference/stream_plot/pie_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({5.0, 3.0, 2.0}));
  const auto labels = Stream(pluss::make_note({"fig", "pear", "plum"}));
  pluss::table::PiePlotOptions options;
  options.show_label = false;
  data.plot().pie(options).save_pdf("chart.pdf");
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

Zero and negative values have no share, so they are left out of the circle.

<!-- example: kindle/reference/stream_plot/pie_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, -1.0, 2.0, 0.0}));
  data.plot().pie().save_pdf("chart.pdf");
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

An error: at least one value must be positive.

<!-- example: kindle/reference/stream_plot/pie_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-1.0, 0.0}));
  try {
    data.plot().pie().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "pie: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pie: Stream::plot().pie: feature 'value' has no positive finite values
```
<!-- /example -->

## See Also

- [`bar`](bar.md): compare values side by side

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="line.html">
    <span class="label">Previous</span>
    <span class="title">line</span>
  </a>
  <a class="next-link" href="scatter.html">
    <span class="label">Next</span>
    <span class="title">scatter</span>
  </a>
</div>

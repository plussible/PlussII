<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6d692c4d80a7 -->

# StreamPlotAccessor::act

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::act(const pluss::table::ActPlotOptions& options = {}) const
```

## What It Does

Draws the autocorrelation: how strongly the values are related to themselves at each distance.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::ActPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `max_lag` | `std::int64_t` | 40 | The largest distance drawn. |
| `show_confidence_band` | `bool` | true | Shade the range expected from unrelated values. |
| `confidence_level` | `double` | 0.95 | How wide that range is. |
| `trace_width` | `float` | 1.2 | Thickness of the marks. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` for unusable settings or values, and when the stream was declared without a value.

## Practical Examples

### Example 1

With the default settings.

<!-- example: kindle/reference/stream_plot/act_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().act().save_pdf("chart.pdf");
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

Every setting that matters for one column.

<!-- example: kindle/reference/stream_plot/act_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::ActPlotOptions options;
  options.max_lag = 4;
  options.show_confidence_band = false;
  options.confidence_level = 0.99;
  options.trace_width = 2.0F;
  data.plot().act(options).save_pdf("chart.pdf");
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

An error: a setting that makes no sense.

<!-- example: kindle/reference/stream_plot/act_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::ActPlotOptions options;
  options.confidence_level = 2.0;
  try {
    data.plot().act(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "act: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
act: flash: confidence_level must be strictly between 0 and 1
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be drawn.

<!-- example: kindle/reference/stream_plot/act_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.plot().act().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "act: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
act: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`line`](line.md): the values in order
- [`hist`](hist.md): counts per interval

<div class="pluss-inline-prev-next">
  <a class="next-link" href="area.html">
    <span class="label">Next</span>
    <span class="title">area</span>
  </a>
</div>

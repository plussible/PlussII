<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cbde91ff7ba5 -->

# StreamPlotAccessor::lag

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::lag(const pluss::table::LagPlotOptions& options = {}) const
```

## What It Does

Draws each value against the one a fixed number of positions earlier. A visible pattern means the values depend on their past.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::LagPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `lag` | `std::int64_t` | 1 | How many positions back. |
| `max_points` | `std::int64_t` | 2500 | Upper limit on the points drawn. |
| `marker_area` | `double` | 16.0 | Size of the points. |
| `trace_width` | `float` | 0.55 | Thickness of the joining trace. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` for unusable settings or values, and when the stream was declared without a value.

## Practical Examples

### Example 1

With the default settings.

<!-- example: kindle/reference/stream_plot/lag_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().lag().save_pdf("chart.pdf");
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

<!-- example: kindle/reference/stream_plot/lag_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::LagPlotOptions options;
  options.lag = 2;
  options.max_points = 100;
  options.marker_area = 40.0;
  options.trace_width = 1.5F;
  data.plot().lag(options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/stream_plot/lag_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::LagPlotOptions options;
  options.lag = 0;
  try {
    data.plot().lag(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag: flash::lagplot: lag must be at least 1
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be drawn.

<!-- example: kindle/reference/stream_plot/lag_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.plot().lag().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`line`](line.md): the values in order
- [`hist`](hist.md): counts per interval

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hist.html">
    <span class="label">Previous</span>
    <span class="title">hist</span>
  </a>
  <a class="next-link" href="line.html">
    <span class="label">Next</span>
    <span class="title">line</span>
  </a>
</div>

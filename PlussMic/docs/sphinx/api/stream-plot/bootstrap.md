<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d8ceaaa215fd -->

# StreamPlotAccessor::bootstrap

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::bootstrap(const pluss::table::BootstrapPlotOptions& options = {}) const
```

## What It Does

Draws how a statistic varies when the values are resampled with replacement many times.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::BootstrapPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `samples` | `std::int64_t` | 300 | How many resamples. |
| `sample_size` | `std::int64_t` | 0 | Values in each; 0 uses the length of the stream. |
| `seed` | `std::uint64_t` | 7 | Starting point of the random choice; the same seed gives the same figure. |
| `bins` | `int` | 24 | Intervals of the histogram. |
| `statistic` | `BootstrapStatistic` | `Mean` | The statistic resampled: `Mean` or `Median`. |
| `trace_width` | `float` | 0.85 | Thickness of the trace. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` for unusable settings or values, and when the stream was declared without a value.

## Practical Examples

### Example 1

With the default settings.

<!-- example: kindle/reference/stream_plot/bootstrap_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().bootstrap().save_pdf("chart.pdf");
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

<!-- example: kindle/reference/stream_plot/bootstrap_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::BootstrapPlotOptions options;
  options.samples = 100;
  options.sample_size = 5;
  options.seed = 11;
  options.bins = 10;
  options.statistic = pluss::table::BootstrapStatistic::Median;
  options.trace_width = 1.5F;
  data.plot().bootstrap(options).save_pdf("chart.pdf");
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

<!-- example: kindle/reference/stream_plot/bootstrap_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::BootstrapPlotOptions options;
  options.samples = 0;
  try {
    data.plot().bootstrap(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "bootstrap: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bootstrap: flash::bootstrapplot: samples must be at least 2
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be drawn.

<!-- example: kindle/reference/stream_plot/bootstrap_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.plot().bootstrap().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "bootstrap: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bootstrap: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`line`](line.md): the values in order
- [`hist`](hist.md): counts per interval

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bar.html">
    <span class="label">Previous</span>
    <span class="title">bar</span>
  </a>
  <a class="next-link" href="box.html">
    <span class="label">Next</span>
    <span class="title">box</span>
  </a>
</div>

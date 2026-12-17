<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 925f3e7e016e -->

# Stream::plot

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
StreamPlotAccessor pluss::kindle::Stream::plot() const
StreamPlotAccessor pluss::kindle::Stream::plot(const pluss::table::DataFramePlotOptions& options) const
```

## What It Does

Opens the chart accessor. Each of its methods builds a figure that can be saved or shown.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::table::DataFramePlotOptions` applied to the charts made. |

## Returns

A `pluss::kindle::StreamPlotAccessor`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

A line through the values.

<!-- example: kindle/reference/stream/plot_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  data.plot().line().save_pdf("line.pdf");
  std::cout << "saved line.pdf\n";
  return 0;
}
```

Output

```text
saved line.pdf
```
<!-- /example -->

### Example 2

A histogram.

<!-- example: kindle/reference/stream/plot_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  data.plot().hist(4).save_pdf("hist.pdf");
  std::cout << "saved hist.pdf\n";
  return 0;
}
```

Output

```text
saved hist.pdf
```
<!-- /example -->

### Example 3

Options apply to every chart from this accessor.

<!-- example: kindle/reference/stream/plot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::DataFramePlotOptions options;
  data.plot(options).bar().save_pdf("bar.pdf");
  std::cout << "saved bar.pdf\n";
  return 0;
}
```

Output

```text
saved bar.pdf
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/plot_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.plot().line().save_pdf("line.pdf");
  std::cout << "saved line.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "plot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
plot: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`describe`](describe.md): statistics instead of a picture

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="percentiles.html">
    <span class="label">Previous</span>
    <span class="title">percentiles</span>
  </a>
  <a class="next-link" href="pow.html">
    <span class="label">Next</span>
    <span class="title">pow</span>
  </a>
</div>

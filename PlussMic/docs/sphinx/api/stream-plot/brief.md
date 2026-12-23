<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a94d13bb68da -->

# StreamPlotAccessor::brief

[Back to StreamPlotAccessor API Reference](../../stream_plot_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio pluss::kindle::StreamPlotAccessor::brief(const pluss::table::BriefPlotOptions& options = {}) const
```

## What It Does

Draws the values themselves as a small table figure.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Settings for this chart; see the fields below. |

### Fields of `pluss::table::BriefPlotOptions`

| Field | Type | Default | Effect |
|---|---|---|---|
| `title` | `std::string` | `"table"` | Heading of the figure. |
| `precision` | `int` | 4 | Digits shown. |
| `include_header` | `bool` | true | Write the column heading. |
| `max_cases` | `std::int64_t` | 10 | Rows shown. |
| `transpose` | `bool` | false | Turn rows into columns. |
| `include_case_index` | `bool` | true | Show the position of each row. |
| `features_per_table` | `std::int64_t` | 0 | Columns per block; a stream has one. |
| `tables_per_row` | `std::int64_t` | 1 | Blocks side by side. |
| `table_gap_spaces` | `std::int64_t` | 4 | Space between blocks. |
| `features` | `FeatureSelection` | empty | Which columns to draw when a table is plotted; a stream has one, so leave it. |

## Returns

A `pluss::pl::Studio` holding the figure. Save it with `save_pdf` or display it with `show`.

## Errors

Raises `pluss::Error` for unusable settings or values, and when the stream was declared without a value.

## Practical Examples

### Example 1

With the default settings.

<!-- example: kindle/reference/stream_plot/brief_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  data.plot().brief().save_pdf("chart.pdf");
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

<!-- example: kindle/reference/stream_plot/brief_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::BriefPlotOptions options;
  options.title = "prices";
  options.precision = 2;
  options.include_header = false;
  options.max_cases = 3;
  options.transpose = true;
  options.include_case_index = false;
  data.plot().brief(options).save_pdf("chart.pdf");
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

Text can be tabled too.

<!-- example: kindle/reference/stream_plot/brief_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "pear"}));
  try {
    data.plot().brief().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "brief: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
brief: Stream::plot().brief: feature 'value' is not a numeric Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be drawn.

<!-- example: kindle/reference/stream_plot/brief_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    data.plot().brief().save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  } catch (const pluss::Error& e) {
    std::cout << "brief: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
brief: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`line`](line.md): the values in order
- [`hist`](hist.md): counts per interval

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="box.html">
    <span class="label">Previous</span>
    <span class="title">box</span>
  </a>
  <a class="next-link" href="density.html">
    <span class="label">Next</span>
    <span class="title">density</span>
  </a>
</div>

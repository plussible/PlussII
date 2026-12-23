<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f153db32a12c -->

# DataFramePlotAccessor::brief

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::brief(
    pluss::RangeView<std::string_view> features = {},
    const BriefPlotOptions& options = {}) const

pluss::pl::Studio& DataFramePlotAccessor::brief(
    pluss::pl::Studio& figure,
    pluss::RangeView<std::string_view> features = {},
    const BriefPlotOptions& options = {}) const
```

## What It Does

Renders a fixed-width, monospace-formatted text table of the requested numeric features'
raw values directly as a pane in a `Studio` — a "table as a figure" rather than any kind of
chart. Unlike every other method on this accessor, `brief()` doesn't plot points, lines,
bars, or bins; it formats each selected feature's values into aligned columns (with an
optional header, row/case index, and truncation past a configurable case limit) and draws
that text as the pane's caption, with the grid, legend, axes, and tick labels all switched
off. This makes it useful for embedding a compact numeric summary alongside real charts —
for example, appended into the same `Studio` returned by another plot call.

```{important} Two distinct overloads: fresh Studio vs. in-place composition
The first overload creates a brand-new `Studio` and returns it, the same as every other
method on this accessor. The second overload instead takes an existing `Studio&` **by
reference**, adds the table pane into it, and returns that same reference — genuinely
appending to a figure you already have, rather than starting a new one. This is the only
method on `DataFramePlotAccessor` that supports this in-place composition pattern; every
other method always constructs and returns a fresh `Studio`.
```

Shares the "empty features means every numeric feature" rule with [`box()`](box.md) — see
that page's important callout for the exact rule and throw text.

- Empty (default) `features` infers every numeric feature — see [`box()`](box.md)'s
  important callout for the exact rule.
- The two-argument-plus-figure overload composes in place into an existing `Studio&`; every
  other method on this accessor (including `brief()`'s own other overload) always creates a
  fresh one — see the important callout above.
- `max_cases` truncates displayed rows, not the underlying feature selection.
- Non-finite cell values always render as the literal text `"nan"`, independent of
  `precision`.
- The rendered pane has no grid, legend, or axis labels — it exists purely to display text.
- Returns a `pluss::pl::Studio` (or `Studio&` for the in-place overload) — see
  [`line()`](line.md)'s important callout for how to view or save the result.

## Parameters

**figure** (`pluss::pl::Studio&`, in-place overload only)

An existing figure to append the table pane into. Must already exist (default-constructed
or returned from an earlier plot call); this overload never creates a new `Studio`.

**features** (`pluss::RangeView<std::string_view>`, default `{}`)

Numeric features to summarize. Empty (the default) infers every numeric feature in the
frame — see [`box()`](box.md)'s important callout for the exact rule.

**options** (`BriefPlotOptions`)

### `BriefPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `title` | `std::string` | `"table"` |
| `precision` | `int` | `4` |
| `include_header` | `bool` | `true` |
| `max_cases` | `std::int64_t` | `10` |
| `transpose` | `bool` | `false` |
| `include_case_index` | `bool` | `true` |
| `features_per_table` | `std::int64_t` | `0` |
| `tables_per_row` | `std::int64_t` | `1` |
| `table_gap_spaces` | `std::int64_t` | `4` |

`title` becomes the pane's own title text. `precision` (floored to `0`) sets fixed-point
decimal places for every cell; a non-finite value always renders as the literal text
`"nan"` regardless of `precision`. `include_header` toggles the column-name header row.
`max_cases` (falling back to `10` if `≤ 0`) caps how many rows are printed before a
trailing `"... (N more cases)"` line is appended; it does not affect which features are
summarized, only how many rows. `transpose = true` swaps the orientation: features become
rows and cases become columns (labeled `"case_0"`, `"case_1"`, ...) instead of the
default features-as-columns, cases-as-rows layout. `include_case_index` toggles a leading
`"case"` index column in the non-transposed layout (ignored when `transpose = true`, which
always uses its own `"feature"` label column instead). `features_per_table` (falling back
to "every feature in one table" if `≤ 0`) splits the feature set into multiple smaller
tables of that width; `tables_per_row` (floored to `1`) then lays those sub-tables out
side by side, `table_gap_spaces` (floored to `1`) spaces between them.

## Returns

For the first overload: `pluss::pl::Studio`, a fresh figure with one pane containing the
formatted table as its caption text (grid, legend, axis labels, and tick labels all
suppressed).

For the second overload: `pluss::pl::Studio&`, the same reference passed in, with the table
pane appended.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options: every numeric feature, up to 10 cases, in a fresh `Studio`.

<!-- example: table/reference/dataframe_plot/brief_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });

  auto chart = metrics.plot().brief();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 2

An explicit feature subset and a custom title.

<!-- example: table/reference/dataframe_plot/brief_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });
  BriefPlotOptions options;
  options.title = "Revenue & Cost";

  auto chart = metrics.plot().brief({"revenue", "cost"}, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 3

`max_cases` truncation on a larger frame.

<!-- example: table/reference/dataframe_plot/brief_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> many_values;
  for (int i = 0; i < 30; ++i) {
    many_values.push_back(100.0 + i);
  }

  auto big = DataFrame({
      {"value", Shelf(pluss::make_series(many_values))},
  });

  BriefPlotOptions capped;
  capped.max_cases = 5;

  auto chart = big.plot().brief({}, capped);
  chart.save_pdf("big_brief.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 4

`transpose = true`: features become rows, cases become columns.

<!-- example: table/reference/dataframe_plot/brief_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });
  BriefPlotOptions transposed;
  transposed.transpose = true;

  auto chart = metrics.plot().brief({}, transposed);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 5

`features_per_table` and `tables_per_row`: splitting a wide feature set into side-by-side sub-tables.

<!-- example: table/reference/dataframe_plot/brief_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });
  BriefPlotOptions split;
  split.features_per_table = 2;
  split.tables_per_row = 2;

  auto chart = metrics.plot().brief({}, split);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 1
```
<!-- /example -->

### Example 6

The in-place overload: appending a `brief()` table into a `Studio` that already has a real chart, rather than creating a separate figure.

<!-- example: table/reference/dataframe_plot/brief_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });
  auto chart = metrics.plot().line({"revenue", "cost"});
  metrics.plot().brief(chart, {"revenue", "cost"});

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 2
```
<!-- /example -->

### Example 7

A non-numeric feature name throws, same as [`box()`](box.md).

<!-- example: table/reference/dataframe_plot/brief_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"region",  Shelf(pluss::make_note({"East", "West", "East"}))},
  });

  try {
    auto bad = tagged.plot().brief({"revenue", "region"});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame::plot().brief: feature 'region' is not a numeric Series
```
<!-- /example -->

### Example 8

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot/brief_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto metrics = DataFrame({
      {"revenue",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}))},
      {"cost",      Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0, 85.0}))},
      {"headcount", Shelf(pluss::make_series({12.0, 14.0, 11.0, 16.0, 15.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().brief();
  } catch (const pluss::Error& e) {
    std::cout << "brief: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
brief: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::box`](box.md): the canonical explanation of the
  "empty features means every numeric feature" rule shared here.
- [`DataFramePlotAccessor::auto_plot`](auto_plot.md): picks a real chart type automatically,
  in contrast to `brief()`'s fixed textual summary.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="box.html">
    <span class="label">Previous</span>
    <span class="title">box</span>
  </a>
  <a class="next-link" href="corr_heatmap.html">
    <span class="label">Next</span>
    <span class="title">corr_heatmap</span>
  </a>
</div>


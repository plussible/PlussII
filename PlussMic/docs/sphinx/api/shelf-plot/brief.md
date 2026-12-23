<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 91c3263ec097 -->

# ShelfPlotAccessor::brief

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::brief(const BriefPlotOptions& options = {}) const

pluss::pl::Studio& ShelfPlotAccessor::brief(
    pluss::pl::Studio& figure,
    const BriefPlotOptions& options = {}) const
```

## What It Does

Renders a fixed-width, monospace-formatted text table of the bound shelf's raw values as
a pane in a `Studio` — the single-series specialization of
[`DataFramePlotAccessor::brief`](../../api/dataframe-plot/brief.md). Like the 2D accessor's
`brief()`, this has two distinct overloads: the first creates a brand-new `Studio` and
returns it; the second takes an existing `Studio&` by reference, appends the table pane
into it in place, and returns that same reference — see the 2D accessor's important callout
for the full explanation of this in-place composition pattern.

- The two-argument-figure overload composes in place into an existing `Studio&`; the other
  overload always creates a fresh one — see
  [`DataFramePlotAccessor::brief`](../../api/dataframe-plot/brief.md)'s important callout.
- `features_per_table`/`tables_per_row` have no visible effect, since there is always
  exactly one feature to lay out.
- Returns a `pluss::pl::Studio` (or `Studio&` for the in-place overload) — see
  [`line()`](line.md) for how to view or save the result.

## Parameters

**figure** (`pluss::pl::Studio&`, in-place overload only)

An existing figure to append the table pane into.

**options** (`BriefPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::brief`](../../api/dataframe-plot/brief.md)
(`title`, `precision`, `include_header`, `max_cases`, `transpose`,
`include_case_index`, `features_per_table`, `tables_per_row`, `table_gap_spaces`).
`features_per_table`/`tables_per_row` have no visible effect here since there is always
exactly one feature (the bound shelf) to lay out.

## Returns

For the first overload: `pluss::pl::Studio`, a fresh figure with one pane containing the
formatted table.

For the second overload: `pluss::pl::Studio&`, the same reference passed in, with the table
pane appended.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default options: a fresh `Studio` with the bound shelf's values as a table.

<!-- example: table/reference/shelf_plot/brief_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}));
  revenue = revenue.name("revenue");

  auto chart = revenue.plot().brief();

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

The in-place overload: appending a `brief()` table into a `Studio` that already has a real chart.

<!-- example: table/reference/shelf_plot/brief_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}));
  auto chart = revenue.plot().line();
  revenue.plot().brief(chart);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
```

Output

```text
panes: 2
```
<!-- /example -->

### Example 3

An explicit `BriefPlotOptions`, transposing the layout.

<!-- example: table/reference/shelf_plot/brief_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}));
  BriefPlotOptions options;
  options.title = "Revenue";
  options.transpose = true;

  auto chart = revenue.plot().brief(options);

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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_plot/brief_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}));
  revenue = revenue.name("revenue");
  Shelf bad;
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
brief: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::brief`](../../api/dataframe-plot/brief.md): the method both
  overloads delegate to.
- [`ShelfPlotAccessor::auto_plot`](auto_plot.md): picks a real chart type automatically,
  in contrast to `brief()`'s fixed textual summary.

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


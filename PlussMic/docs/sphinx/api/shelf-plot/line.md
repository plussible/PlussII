<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e188bf8e8fd6 -->

# ShelfPlotAccessor::line

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::line() const
pluss::pl::Studio ShelfPlotAccessor::line(const Shelf& x) const
pluss::pl::Studio ShelfPlotAccessor::line(const LinePlotOptions& options) const
pluss::pl::Studio ShelfPlotAccessor::line(const Shelf& x, const LinePlotOptions& options) const
```

## What It Does

Draws a single line trace of the bound shelf's own values, against either a plain case
index (no `x` given) or an explicit companion `Shelf` used as the x-axis. This is the
single-series specialization of
[`DataFramePlotAccessor::line`](../../api/dataframe-plot/line.md): internally, `line()`
wraps the bound shelf (and, if given, `x`) into a one- or two-column `DataFrame` and calls
straight into that method — every field of `LinePlotOptions` behaves identically to its 2D
counterpart, and this page's callouts on naming and row-label handling apply to every other
method on this accessor too, not just `line()`.

```{important} How a wrapped Shelf becomes a named column and inherits row labels
Every method on this accessor that takes one or more `Shelf` arguments builds a small
internal `DataFrame` before delegating. Each shelf becomes one column, named after that
shelf's own `name()` if it has one (set via `name(...)`, checked via `named()`); otherwise a
generic fallback name is used — `"value"` for the bound shelf itself, `"x"` for a
companion x-axis shelf (other methods on this accessor use `"hue"`, `"label"`, or
`"group"` for their own second-shelf arguments, documented on their own pages). Row
(case) labels for the resulting frame come from whichever shelf involved actually has
them: the bound value shelf is checked first, then the companion shelf — the first one
found wins, and if neither has row labels the frame falls back to a plain numeric case
index, exactly like a `DataFrame` built without explicit row labels.
```

- Wraps the bound shelf (and any companion shelf) into a small internal `DataFrame` and
  delegates to [`DataFramePlotAccessor::line`](../../api/dataframe-plot/line.md) — see the
  important callout above for exactly how naming and row-label inheritance work.
- A companion `x` shelf must match the bound shelf's size, or the call throws.
- `LinePlotOptions` behaves identically to its 2D counterpart.
- Returns a `pluss::pl::Studio`, never printed as text — see
  [`DataFramePlotAccessor::line`](../../api/dataframe-plot/line.md)'s important callout for
  how to view or save the result.

## Parameters

**x** (`const Shelf&`, optional)

A companion shelf used as the x-axis. Must be the same size as the bound shelf — a
mismatched size throws `"Shelf::plot: shelf size mismatch"`. Omitted means the
x-axis falls back to the resulting frame's own row labels (or a plain case index — see
the important callout above), exactly like
[`DataFramePlotAccessor::line`](../../api/dataframe-plot/line.md) with no `x_feature`
and no `default_x_feature` set.

**options** (`LinePlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::line`](../../api/dataframe-plot/line.md)
(`alpha`, `line_width`, `y_limit_method`, `align`) — see that page for each field's
meaning. `align` is doubly inert at this layer: `x`'s own size check above
(`"Shelf::plot: shelf size mismatch"`) throws unconditionally on a mismatch, before
any `align`-aware reconciliation could ever run.

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single, unlabeled (no-legend) line trace of the
    bound shelf's values.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

No companion shelf: the x-axis falls back to a plain case index.

<!-- example: table/reference/shelf_plot/line_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  revenue = revenue.name("revenue");

  auto chart = revenue.plot().line();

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

An explicit companion shelf as the x-axis.

<!-- example: table/reference/shelf_plot/line_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  auto month = Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}));
  month = month.name("month");

  auto chart = revenue.plot().line(month);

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

An explicit `LinePlotOptions`, tuning opacity and the y-axis fit.

<!-- example: table/reference/shelf_plot/line_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  auto month = Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}));
  LinePlotOptions options;
  options.alpha = 0.85;
  options.y_limit_method = pluss::pl::LimitMethod::Tight;

  auto chart = revenue.plot().line(month, options);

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

Row labels are inherited from whichever operand actually has them — here, from `month` since the bound `revenue` shelf itself has none.

<!-- example: table/reference/shelf_plot/line_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labeled_revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))
                              .label().set(Shelf(pluss::make_note({"Q1", "Q2", "Q3", "Q4"})));

  auto chart = labeled_revenue.plot().line();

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

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_plot/line_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  revenue = revenue.name("revenue");
  Shelf bad;
  try {
    auto chart = bad.plot().line();
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
line: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::line`](../../api/dataframe-plot/line.md): the method this
  delegates to, and the canonical explanation of `Studio`'s view/save mechanics.
- [`ShelfPlotAccessor::step`](step.md) / [`area`](area.md): the same shape, drawn as a
  step function or a filled area instead of a straight line.
- [`ShelfPlotAccessor::scatter`](scatter.md): unconnected points against a required
  companion shelf, instead of a connected line against an optional one.
- [`Shelf::plot`](../shelf/plot.md): how to enter this accessor in the first place.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lag.html">
    <span class="label">Previous</span>
    <span class="title">lag</span>
  </a>
  <a class="next-link" href="pie.html">
    <span class="label">Next</span>
    <span class="title">pie</span>
  </a>
</div>


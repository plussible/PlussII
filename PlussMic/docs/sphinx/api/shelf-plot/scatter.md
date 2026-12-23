<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 86ba006e5fd6 -->

# ShelfPlotAccessor::scatter

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::scatter(const Shelf& x) const
pluss::pl::Studio ShelfPlotAccessor::scatter(const Shelf& x, const ScatterPlotOptions& options) const
pluss::pl::Studio ShelfPlotAccessor::scatter(const Shelf& x, const Shelf& hue) const
pluss::pl::Studio ShelfPlotAccessor::scatter(const Shelf& x, const Shelf& hue, const ScatterPlotOptions& options) const
```

## What It Does

Draws one point per row at `(x, value)`, where `value` is the bound shelf, optionally
split into separate, distinctly colored/labeled point groups by a companion `hue` shelf.
The single-series specialization of
[`DataFramePlotAccessor::scatter`](../../api/dataframe-plot/scatter.md).

Unlike every other method on this accessor, `scatter()` has **no zero-argument overload**
— `x` is always required, since a scatter plot needs two independent axes, not one axis
plus a case index the way [`line()`](line.md)/[`step()`](step.md)/[`area()`](area.md) fall
back to row labels.

See [`line()`](line.md)'s important callout for the shared naming and row-label
inheritance rules — here, `x` wraps to a column named `"x"` (or its own `name()`)
and `hue` wraps to a column named `"hue"` (or its own `name()`), following the
exact same fallback-naming pattern.

```{important} hue must be Note-, Timeline-, or TimeIndex-kind, same as the 2D accessor
Because `scatter()` always delegates to
[`DataFramePlotAccessor::scatter`](../../api/dataframe-plot/scatter.md)'s explicit
`hue_feature` argument (never through `default_hue_feature`), a `hue` shelf that resolves
to a plain numeric `Series` throws `"DataFrame::plot().scatter: hue feature 'hue' must be
note-like or time-like"` — see that page's important callout for the full rule. If you want
to color by a numeric value, bucket or cast it to text first.
```

- No zero-argument overload — `x` is always required, unlike every other chart method on
  this accessor.
- `hue` must resolve to a Note-, Timeline-, or TimeIndex-kind shelf, or the call throws.
- A mismatched-size `x` or `hue` throws `"Shelf::plot: shelf size mismatch"`.
- `fit_line = true` overlays a line of best fit — one per hue group when `hue` is given.
  For fit shapes beyond a polynomial least-squares fit, see the note above and Example 6
  for `PlussPl`'s `flash::regplot`/`flash::lmplot` instead.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**x** (`const Shelf&`, required)

The companion shelf for the horizontal axis. Must match the bound shelf's size, or
the call throws `"Shelf::plot: shelf size mismatch"`.

**hue** (`const Shelf&`, optional)

Optional companion shelf splitting points into separate colored/labeled groups. Must
be Note-, Timeline-, or TimeIndex-kind — see the important callout above.

**options** (`ScatterPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::scatter`](../../api/dataframe-plot/scatter.md)
(`alpha`, `line_width`, `fit_line`, `fit_order`, `fit_ci`, `fit_confidence_level`).

## Returns

`pluss::pl::Studio`
    A figure with one pane: a single point trace with no hue, or one point trace per
    distinct hue value when `hue` is given.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Plain scatter, no hue.

<!-- example: table/reference/shelf_plot/scatter_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  midterm = midterm.name("midterm");

  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  final_ = final_.name("final");

  auto chart = final_.plot().scatter(midterm);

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

With a categorical hue shelf.

<!-- example: table/reference/shelf_plot/scatter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  auto cohort = Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}));
  cohort = cohort.name("cohort");

  auto chart = final_.plot().scatter(midterm, cohort);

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

An explicit `ScatterPlotOptions`.

<!-- example: table/reference/shelf_plot/scatter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  auto cohort = Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}));
  ScatterPlotOptions options;
  options.alpha = 0.6;
  options.line_width = 1.5;

  auto chart = final_.plot().scatter(midterm, cohort, options);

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

`fit_line = true`, no hue.

<!-- example: table/reference/shelf_plot/scatter_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  ScatterPlotOptions options;
  options.fit_line = true;

  auto chart = final_.plot().scatter(midterm, options);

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

`fit_line = true` together with a `hue` shelf: one fit line per hue group, color-matched to its own group's points.

<!-- example: table/reference/shelf_plot/scatter_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  auto cohort = Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}));
  ScatterPlotOptions options;
  options.fit_line = true;

  auto chart = final_.plot().scatter(midterm, cohort, options);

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

Reaching past `fit_line` for `PlussPl`'s `flash::regplot` directly.

<!-- example: table/reference/shelf_plot/scatter_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));

  pluss::Series midterm_series = midterm.value();
  pluss::Series final_series = final_.value();

  auto fig = pluss::pl::studio("scores_fit");
  auto& pane = fig.pane2();
  pane.x_label("midterm").y_label("final");
  pluss::pl::flash::regplot(pane, midterm_series, final_series);

  std::cout << "traces: " << pane.trace_count() << "\n";
  return 0;
}
```

Output

```text
traces: 2
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_plot/scatter_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  midterm = midterm.name("midterm");

  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  final_ = final_.name("final");
  Shelf bad;
  try {
    auto chart = bad.plot().scatter(midterm);
  } catch (const pluss::Error& e) {
    std::cout << "scatter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scatter: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::scatter`](../../api/dataframe-plot/scatter.md): the method this
  delegates to, including the full `hue_feature` type-requirement explanation and the
  fuller `flash::regplot` writeup in its Example 9.
- [`ShelfPlotAccessor::line`](line.md): connected points against an optional companion
  shelf, instead of an unconnected cloud against a required one.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pie.html">
    <span class="label">Previous</span>
    <span class="title">pie</span>
  </a>
  <a class="next-link" href="step.html">
    <span class="label">Next</span>
    <span class="title">step</span>
  </a>
</div>


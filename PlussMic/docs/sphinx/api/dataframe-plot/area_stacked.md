<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ff1e9c300fa5 -->

# DataFramePlotAccessor::area_stacked

[Back to DataFramePlotAccessor API Reference](../../dataframe_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio DataFramePlotAccessor::area_stacked() const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(const AreaStackedPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::string_view x_feature, const AreaStackedPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(pluss::RangeView<std::string_view> y_features, const AreaStackedPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::initializer_list<std::string_view> y_features, const AreaStackedPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::string_view x_feature, pluss::RangeView<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::string_view x_feature, std::initializer_list<std::string_view> y_features) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::string_view x_feature, pluss::RangeView<std::string_view> y_features, const AreaStackedPlotOptions& options) const

pluss::pl::Studio DataFramePlotAccessor::area_stacked(std::string_view x_feature, std::initializer_list<std::string_view> y_features, const AreaStackedPlotOptions& options) const
```

## What It Does

Draws several numeric y-features as a **stacked** area chart: each feature's values
accumulate on top of the running total of the features drawn before it, so the topmost
edge of the last trace represents the sum of every requested feature at that x position.
This is the composition view — "how much does each part contribute to the whole, at each
point" — as opposed to [`area()`](area.md), which draws independently overlapping
(non-accumulating) filled regions. Unlike every other line/area method on this accessor,
there is **no single-feature overload**: `area_stacked()` only accepts a `RangeView` or
`initializer_list` of y-features, since stacking a single feature on its own is a
degenerate case.

See [`line()`](line.md) for the shared x-axis-resolution rules (explicit argument, then
`options.default_x_feature`, then the frame's row labels titled `"case"`) and the
`Studio`-return / no-`cout` mechanics common to this whole accessor.

```{note} Each layer's fill actually reaches down to zero, not to the layer below it
Internally, each successive layer's cumulative top is computed correctly (feature 2's
"top" is feature 1's top plus feature 2's own height, and so on) — the stacking math itself
is exact. But each layer is filled from its own cumulative top down to a flat baseline of
`0`, not down to the previous layer's top. The correct stacked *shape* still comes through,
because each later (taller) layer is drawn on top of the earlier ones in the same pane and
visually covers the redundant region beneath it — but with the default semi-transparent
`alpha` (`0.7`), the color in an area where multiple layers overlap is a blend of every
layer drawn there, not a single flat color unique to one band. If a fully solid per-band
look matters, raise `alpha` toward `1.0` in `AreaStackedPlotOptions` so each later layer's
fill more fully occludes the ones beneath it.
```

- No single-feature overload exists — only `RangeView`/`initializer_list` forms.
- At least one y-feature is required.
- Each layer's fill reaches down to a flat `0` baseline, not the previous layer's top — see
  the note above for the practical implication on overlapping-fill color.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md)'s important callout for how to
  view or save the result.

## Parameters

**y_features** (`pluss::RangeView<std::string_view>` or `std::initializer_list<std::string_view>`)

Numeric features to stack, in the order they're accumulated — the first feature forms
the bottom band, the last feature's cumulative top is the total across all of them. At
least one is required — an empty list throws `"DataFrame::plot().area_stacked: at least
one y feature is required"`.

**x_feature** (`std::string_view`)

Same three-step resolution as [`line()`](line.md).

**options** (`AreaStackedPlotOptions`)

### `AreaStackedPlotOptions` fields

| Field | Type | Default |
|---|---|---|
| `alpha` | `double` | `0.7` |
| `line_width` | `double` | `1.2` |

`alpha` defaults lower than both [`line()`](line.md) (`1.0`) and [`area()`](area.md)
(`0.88`) — see the note above for why: with several stacked, overlapping fills, a lower
default opacity keeps the underlying grid and boundary lines visible through the stack.

## Returns

`pluss::pl::Studio`
    A figure with one pane containing one filled area trace per requested y-feature, each
    one's top edge representing the running cumulative total up to and including that
    feature.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A two-feature stack with an explicit x-axis — `total`'s implied height at any point is `sales + returns_cost` combined.

<!-- example: table/reference/dataframe_plot/area_stacked_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });

  auto chart = breakdown.plot().area_stacked("month", {"sales", "returns_cost"});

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

Three features stacked, via a reusable `RangeView` built at runtime.

<!-- example: table/reference/dataframe_plot/area_stacked_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto breakdown3 = DataFrame({
      {"month",   Shelf(pluss::make_note({"Jan", "Feb", "Mar"}))},
      {"product", Shelf(pluss::make_series({60.0, 70.0, 55.0}))},
      {"support", Shelf(pluss::make_series({20.0, 18.0, 22.0}))},
      {"other",   Shelf(pluss::make_series({5.0, 6.0, 4.0}))},
  });

  std::vector<std::string_view> parts{"product", "support", "other"};
  auto chart = breakdown3.plot().area_stacked("month", parts);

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

No `x_feature`: falls back to the frame's own row labels, exactly like every other chart method on this accessor — see [`line()`](line.md)'s Example 3.

<!-- example: table/reference/dataframe_plot/area_stacked_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });
  auto chart = breakdown.plot().area_stacked({"sales", "returns_cost"});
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

An explicit `AreaStackedPlotOptions`, raising opacity for a more solid-looking stack (accepting more blending obscurity for earlier layers, per the note above).

<!-- example: table/reference/dataframe_plot/area_stacked_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });
  AreaStackedPlotOptions stacked_options;
  stacked_options.alpha = 0.95;
  stacked_options.line_width = 1.5;

  auto chart = breakdown.plot().area_stacked("month", {"sales", "returns_cost"}, stacked_options);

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

The `initializer_list` overload with an explicit options object.

<!-- example: table/reference/dataframe_plot/area_stacked_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  AreaStackedPlotOptions stacked_options;
  stacked_options.alpha = 0.95;
  stacked_options.line_width = 1.5;
  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });
  auto chart = breakdown.plot().area_stacked("month", {"sales", "returns_cost"}, stacked_options);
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

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_plot/area_stacked_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().area_stacked("month", {"sales", "returns_cost"});
  } catch (const pluss::Error& e) {
    std::cout << "area_stacked: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
area_stacked: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::area`](area.md): the non-stacking, overlapping-fill sibling.
- [`DataFramePlotAccessor::bar_stacked`](bar_stacked.md): the same accumulating idea, drawn
  as discrete bars instead of continuous filled regions.
- [`DataFramePlotAccessor::line`](line.md): the canonical explanation of this accessor's
  shared x-axis and `Studio`-return mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="area.html">
    <span class="label">Previous</span>
    <span class="title">area</span>
  </a>
  <a class="next-link" href="auto_plot.html">
    <span class="label">Next</span>
    <span class="title">auto_plot</span>
  </a>
</div>


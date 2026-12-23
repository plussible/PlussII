<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0a12df6f2712 -->

# ShelfPlotAccessor::area

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::area() const
pluss::pl::Studio ShelfPlotAccessor::area(const Shelf& x) const
pluss::pl::Studio ShelfPlotAccessor::area(const AreaPlotOptions& options) const
pluss::pl::Studio ShelfPlotAccessor::area(const Shelf& x, const AreaPlotOptions& options) const
```

## What It Does

Identical in shape to [`line()`](line.md), but the trace is filled down to the baseline
instead of drawn as a bare line — the single-series specialization of
[`DataFramePlotAccessor::area`](../../api/dataframe-plot/area.md). See [`line()`](line.md)
for the full naming and row-label inheritance rules shared by every method on this
accessor.

- Shares every mechanic described on [`line()`](line.md)'s page except the filled trace
  shape and `AreaPlotOptions`'s lower default `alpha`.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**x** (`const Shelf&`, optional)

Same as [`line()`](line.md)'s `x`.

**options** (`AreaPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::area`](../../api/dataframe-plot/area.md) (`alpha`,
`line_width`, `align`) — note `alpha` defaults lower here (`0.88`) than `line()`'s
`1.0`. `align` is inert here, same as [`line()`](line.md).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single filled area trace of the bound shelf's
    values.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

No companion shelf: falls back to a plain case index.

<!-- example: table/reference/shelf_plot/area_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  amount = amount.name("amount");

  auto chart = amount.plot().area();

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

<!-- example: table/reference/shelf_plot/area_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  auto month = Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}));
  month = month.name("month");

  auto chart = amount.plot().area(month);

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

An explicit `AreaPlotOptions`, raising opacity toward fully opaque.

<!-- example: table/reference/shelf_plot/area_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  auto month = Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}));
  AreaPlotOptions options;
  options.alpha = 1.0;
  options.line_width = 2.0;

  auto chart = amount.plot().area(month, options);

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

<!-- example: table/reference/shelf_plot/area_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  amount = amount.name("amount");
  Shelf bad;
  try {
    auto chart = bad.plot().area();
  } catch (const pluss::Error& e) {
    std::cout << "area: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
area: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfPlotAccessor::line`](line.md): the unfilled counterpart, and the canonical
  explanation of this accessor's naming and row-label mechanics.
- [`DataFramePlotAccessor::area`](../../api/dataframe-plot/area.md): the method this
  delegates to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="act.html">
    <span class="label">Previous</span>
    <span class="title">act</span>
  </a>
  <a class="next-link" href="auto_plot.html">
    <span class="label">Next</span>
    <span class="title">auto_plot</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9ffa7b422b5e -->

# ShelfPlotAccessor::bar

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::bar() const
pluss::pl::Studio ShelfPlotAccessor::bar(const Shelf& x) const
pluss::pl::Studio ShelfPlotAccessor::bar(const BarPlotOptions& options) const
pluss::pl::Studio ShelfPlotAccessor::bar(const Shelf& x, const BarPlotOptions& options) const
```

## What It Does

Draws one bar per row for the bound shelf's values, against an optional companion `x`
shelf — the single-series specialization of
[`DataFramePlotAccessor::bar`](../../api/dataframe-plot/bar.md). Same shape and naming
rules as [`line()`](line.md).

- Shares every mechanic described on [`line()`](line.md)'s page.
- `ci_enabled = true` behaves identically to
  [`DataFramePlotAccessor::bar`](../../api/dataframe-plot/bar.md)'s — see that page for
  the full aggregation rule.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**x** (`const Shelf&`, optional)

Same as [`line()`](line.md)'s `x`.

**options** (`BarPlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::bar`](../../api/dataframe-plot/bar.md)
(`ci_enabled`, `ci_level`, `horizontal`, `align`). `ci_enabled = true` still aggregates
rows sharing the same `x` position into a mean-plus-confidence-interval bar, exactly as
on the 2D accessor — useful when `x` has repeated values. `align` is inert here, same
as [`line()`](line.md).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single bar trace of the bound shelf's values.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

No companion shelf: falls back to a plain case index.

<!-- example: table/reference/shelf_plot/bar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({320.0, 180.0, 240.0}));
  amount = amount.name("amount");

  auto chart = amount.plot().bar();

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

An explicit companion shelf as the category axis.

<!-- example: table/reference/shelf_plot/bar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amount = Shelf(pluss::make_series({320.0, 180.0, 240.0}));
  auto city = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  city = city.name("city");

  auto chart = amount.plot().bar(city);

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

`ci_enabled = true` — rows sharing the same `x` value aggregate into a mean bar with a confidence-interval whisker.

<!-- example: table/reference/shelf_plot/bar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeated_amount = Shelf(pluss::make_series({300.0, 320.0, 340.0, 175.0, 185.0}));
  repeated_amount = repeated_amount.name("amount");

  auto repeated_city = Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}));
  repeated_city = repeated_city.name("city");

  BarPlotOptions options;
  options.ci_enabled = true;
  options.ci_level = 0.90;

  auto chart = repeated_amount.plot().bar(repeated_city, options);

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

<!-- example: table/reference/shelf_plot/bar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({320.0, 180.0, 240.0}));
  amount = amount.name("amount");
  Shelf bad;
  try {
    auto chart = bad.plot().bar();
  } catch (const pluss::Error& e) {
    std::cout << "bar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bar: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::bar`](../../api/dataframe-plot/bar.md): the method this
  delegates to.
- [`ShelfPlotAccessor::box`](box.md) / [`violin`](violin.md): distribution-shape
  summaries, an alternative to `ci_enabled`'s mean-and-interval view.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="auto_plot.html">
    <span class="label">Previous</span>
    <span class="title">auto_plot</span>
  </a>
  <a class="next-link" href="bootstrap.html">
    <span class="label">Next</span>
    <span class="title">bootstrap</span>
  </a>
</div>


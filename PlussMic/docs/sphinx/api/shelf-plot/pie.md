<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 185d8608ee4d -->

# ShelfPlotAccessor::pie

[Back to ShelfPlotAccessor API Reference](../../shelf_plot_api_reference)

## Signature

```cpp
pluss::pl::Studio ShelfPlotAccessor::pie() const
pluss::pl::Studio ShelfPlotAccessor::pie(const PiePlotOptions& options) const
pluss::pl::Studio ShelfPlotAccessor::pie(const Shelf& labels) const
pluss::pl::Studio ShelfPlotAccessor::pie(const Shelf& labels, const PiePlotOptions& options) const
```

## What It Does

Draws a pie chart from the bound shelf's values, with slice labels coming either from an
explicit companion `labels` shelf or (if omitted) from the wrapped frame's own row
labels — the single-series specialization of
[`DataFramePlotAccessor::pie`](../../api/dataframe-plot/pie.md).

```{important} Non-positive and non-finite values are silently dropped, not zero-sized slices
Exactly like [`DataFramePlotAccessor::pie`](../../api/dataframe-plot/pie.md), only rows
where the bound shelf's value is both finite and strictly greater than zero survive. A
shelf with no positive finite values throws `"DataFrame::plot().pie: feature 'value' has
no positive finite values"` — see that page's important callout for the full rule,
including how percentages are computed against the filtered total.
```

- Only finite, strictly positive values are plotted; everything else is silently dropped —
  see the important callout above.
- `labels` omitted falls back to the wrapped frame's own row labels — see
  [`line()`](line.md)'s row-label inheritance rule.
- An entirely-filtered-out shelf throws rather than producing an empty chart.
- Returns a `pluss::pl::Studio` — see [`line()`](line.md) for how to view or save the
  result.

## Parameters

**labels** (`const Shelf&`, optional)

A companion shelf whose values label each slice. Must match the bound shelf's size,
or the call throws `"Shelf::plot: shelf size mismatch"`. Omitted falls back to the
wrapped frame's own row labels — see [`line()`](line.md)'s row-label inheritance rule.

**options** (`PiePlotOptions`)

The identical options documented on
[`DataFramePlotAccessor::pie`](../../api/dataframe-plot/pie.md)
(`show_label`, `show_percent`, `show_value`, `precision`, `separator`).

## Returns

`pluss::pl::Studio`
    A figure with one pane containing a single pie trace.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

An explicit `labels` shelf.

<!-- example: table/reference/shelf_plot/pie_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}));
  spend = spend.name("spend");

  auto category = Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}));
  category = category.name("category");

  auto chart = spend.plot().pie(category);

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

No `labels`: falls back to the bound shelf's own row labels.

<!-- example: table/reference/shelf_plot/pie_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto labeled_spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}))
                            .label().set(Shelf(pluss::make_note({"eng", "sales", "support", "marketing"})));

  auto chart = labeled_spend.plot().pie();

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

An explicit `PiePlotOptions`.

<!-- example: table/reference/shelf_plot/pie_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}));
  auto category = Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}));
  PiePlotOptions options;
  options.show_value = true;
  options.separator = " — ";
  options.precision = 0;

  auto chart = spend.plot().pie(category, options);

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

<!-- example: table/reference/shelf_plot/pie_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto spend = Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}));
  spend = spend.name("spend");

  auto category = Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}));
  category = category.name("category");
  Shelf bad;
  try {
    auto chart = bad.plot().pie(category);
  } catch (const pluss::Error& e) {
    std::cout << "pie: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pie: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFramePlotAccessor::pie`](../../api/dataframe-plot/pie.md): the method this
  delegates to.
- [`ShelfPlotAccessor::bar`](bar.md): a composition-friendly alternative when exact
  comparison between category sizes matters more than "share of a whole."

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="line.html">
    <span class="label">Previous</span>
    <span class="title">line</span>
  </a>
  <a class="next-link" href="scatter.html">
    <span class="label">Next</span>
    <span class="title">scatter</span>
  </a>
</div>


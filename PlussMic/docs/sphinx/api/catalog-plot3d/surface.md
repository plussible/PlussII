<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4343341d59d1 -->

# CatalogPlot3DAccessor::surface

[Back to CatalogPlot3DAccessor API Reference](../../catalog_plot3d_accessor_api_reference)

## Signature

```cpp
pluss::pl::Studio CatalogPlot3DAccessor::surface(
    std::string_view x_key,
    std::string_view y_key,
    std::string_view z_key,
    pluss::table::DataFrame::GroupOp op = pluss::table::DataFrame::GroupOp::Mean,
    const pluss::table::Surface3DPlotOptions& options = {}) const

pluss::pl::Studio CatalogPlot3DAccessor::surface(
    std::string_view x_key,
    std::string_view y_key,
    std::string_view z_key,
    pluss::table::DataFrame::GroupOp op,
    const pluss::kindle::CatalogSurface3DPlotOptions& options) const
```

## What It Does

Lines the three keys up row by row, then draws them with
[`DataFramePlot3DAccessor::surface`](../dataframe-plot3d/surface.md). The keys may have different lengths, and other keys in
the catalog play no part.

Which rows are drawn:

| Policy in force | Rows |
|---|---|
| `options.ragged`, when set | as it says |
| otherwise the catalog's own, from [`ragged`](../catalog/ragged.md) | as it says |
| otherwise | the rows all three keys have, matched by label when all three are labelled, else by position |

A point needs an `x`, a `y` and a `z`, so a row left without one of them is not drawn. A policy that fills absent entries
keeps such rows with the fill value.

See [`DataFramePlot3DAccessor::surface`](../dataframe-plot3d/surface.md) for how the grid is built (the distinct values of
`y_key` as rows, those of `x_key` as columns, `z_key` aggregated into each cell with `op`) and how missing `(x, y)`
combinations are filled.

## Parameters

**x_key**, **y_key**, **z_key** (`std::string_view`, required)

Must all exist in the catalog — an unknown key throws before anything is drawn.

**op** (`pluss::table::DataFrame::GroupOp`, default `Mean`)

The aggregation applied per grid cell — see
[`DataFramePlot3DAccessor::surface`](../dataframe-plot3d/surface.md) for
the remaining numeric-rendering constraints after pivoting.

**options** (`const Surface3DPlotOptions&`)

Same `scene`/`trace` shape documented on
[`CatalogPlot3DAccessor::scatter`](scatter.md).

**options** (`const pluss::kindle::CatalogSurface3DPlotOptions&`)

| Field | Meaning |
|---|---|
| `surface` | the scene and trace settings of the first overload |
| `ragged` | the policy that lines the keys up; unset leaves it to the catalog |

## Returns

`pluss::pl::Studio`
    A figure with one 3D pane containing a single filled surface-mesh trace over the
    aggregated grid.

## Examples

Example 1. Default `op` (`Mean`): a numeric `hour`/`depth_m` grid, aggregated by mean
`temp_c`.

```cpp
using namespace pluss::kindle::literals;

auto grid_data = pluss::kindle::Catalog({
    "hour"_k = pluss::kindle::Stream(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0})),
    "depth_m"_k = pluss::kindle::Stream(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0})),
    "temp_c"_k = pluss::kindle::Stream(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5})),
});

auto chart = grid_data.plot3d().surface("hour", "depth_m", "temp_c");
chart.show();
```

`hour`'s two distinct values (`0.0`, `12.0`) become x-columns; `depth_m`'s three distinct
values (`10.0`, `20.0`, `30.0`) become y-rows; each cell is the mean `temp_c` for that
hour/depth combination — here, each combination happens to have exactly one matching row.

![Output of Example 1](img/surface-1.svg)

Example 2. A different aggregation (`Max`) with a `Topology`-preset scene.

```cpp
using namespace pluss::kindle::literals;

auto grid_data = pluss::kindle::Catalog({
    "hour"_k = pluss::kindle::Stream(pluss::make_series({0.0, 12.0, 0.0, 12.0, 0.0, 12.0})),
    "depth_m"_k = pluss::kindle::Stream(pluss::make_series({10.0, 10.0, 20.0, 20.0, 30.0, 30.0})),
    "temp_c"_k = pluss::kindle::Stream(pluss::make_series({18.0, 20.0, 15.0, 16.5, 12.0, 12.5})),
});

pluss::table::Surface3DPlotOptions options;
options.scene.preset = pluss::pl::flash::ScenePreset3D::Topology;

auto chart = grid_data.plot3d().surface(
    "hour", "depth_m", "temp_c", pluss::table::DataFrame::GroupOp::Max, options);
chart.show();
```

![Output of Example 2](img/surface-2.svg)

Example 3. Uneven keys. `depth_m` and `temp_c` have no reading for the last two hours, so only the labels all three keys
share are drawn; a policy with a fill value keeps every `hour` instead.

```cpp
using namespace pluss::kindle::literals;

const auto labelled = [](std::vector<double> values, std::vector<std::string> labels) {
  return pluss::kindle::Stream(pluss::make_series(values), std::nullopt, pluss::table::Shelf(pluss::make_note(labels)));
};
auto grid_data = pluss::kindle::Catalog({
    "hour"_k = labelled({0.0, 12.0, 0.0, 12.0, 0.0, 12.0}, {"a", "b", "c", "d", "e", "f"}),
    "depth_m"_k = labelled({10.0, 10.0, 20.0, 20.0}, {"a", "b", "c", "d"}),
    "temp_c"_k = labelled({18.0, 20.0, 15.0, 16.5}, {"a", "b", "c", "d"}),
});

auto shared = grid_data.plot3d().surface("hour", "depth_m", "temp_c");  // rows a to d

pluss::kindle::CatalogSurface3DPlotOptions options;
options.ragged = pluss::kindle::RaggedPolicy{};
options.ragged->alignment = pluss::mic::Policy::Matching::Label;
options.ragged->absent = pluss::mic::Policy::Absent::Fill;
options.ragged->fill = pluss::mic::FillValue(0.0);
options.ragged->materialize = pluss::mic::Policy::Materialize::Pad;
auto padded = grid_data.plot3d().surface("hour", "depth_m", "temp_c", pluss::table::DataFrame::GroupOp::Mean, options);
shared.show();
padded.show();
```

## Notes

- All three keys must exist in the catalog — an unknown key throws
  `"Catalog::plot3d().surface: unknown x key '<name>'"` (or `y`/`z`) before anything
  is drawn.
- See [`DataFramePlot3DAccessor::surface`](../dataframe-plot3d/surface.md) for the grid-aggregation rules and zero-fill
  behavior for missing `(x, y)` combinations.
- Returns a `pluss::pl::Studio` — see
  [`CatalogPlotAccessor::line`](../catalog-plot/line.md)'s important callout for how to view
  or save the result.

## See Also

- [`CatalogPlot3DAccessor::wireframe`](wireframe.md): the identical grid construction,
  rendered as mesh edges instead of a filled surface.
- [`DataFramePlot3DAccessor::surface`](../dataframe-plot3d/surface.md): the full mechanics
  this method delegates to.
- [`Catalog::ragged`](../catalog/ragged.md): the policy a catalog carries.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scatter.html">
    <span class="label">Previous</span>
    <span class="title">scatter</span>
  </a>
  <a class="next-link" href="wireframe.html">
    <span class="label">Next</span>
    <span class="title">wireframe</span>
  </a>
</div>

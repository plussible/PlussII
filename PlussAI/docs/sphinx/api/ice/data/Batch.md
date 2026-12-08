# `pluss::ai::ice::data::Batch`

The `Layout`-tagged, categorical-aware batch
[`DataSet`](DataSet.md)/[`TimeSeriesDataSet`](TimeSeriesDataSet.md)
materialize and every [`Source`](../source/Source.md)'s
`*_batches()` accessors hold -- distinct from the core
[`ice::Batch`](../step/Batch.md)
[`Source::transfer_batch`](../source/Source/transfer_batch.md)
converts *to*. Every page in this family says "core `Batch`" or
"`data::Batch`" explicitly to keep the two apart; see
[`data`'s own Introduction](Introduction.md#two-batch-types) for why
there are two.

## Signature

```cpp
explicit pluss::ai::ice::data::Batch::Batch(pluss::ai::ice::data::Layout layout = pluss::ai::ice::data::Layout::CrossSection) noexcept;
```

## Construction

```cpp
data::Batch batch(data::Layout::CrossSection);  // or TimeSeries/Panel/Sequence/Trajectory
batch.set("features", x);                        // add a named field
batch.set_target(y);                              // set the target, separately
```

Hand-built directly (what
[`TensorSource`](../source/TensorSource.md)'s own
`do_transfer_batch`-equivalent construction does for the core
`ice::Batch`; `data::Batch` itself is built the same way by
[`DataSetSource`](../source/DataSetSource.md)'s own plumbing), or
materialized by [`DataSet::from_frame`](DataSet/from_frame.md)/
[`TimeSeriesDataSet::from_dataframe`](TimeSeriesDataSet/from_dataframe.md).

## State

`layout()`
: Fixed at construction -- see [`layout`](Batch/layout.md).

## Methods

| Method | Returns | Covered on |
| --- | --- | --- |
| `layout()` | `Layout` | [`layout`](Batch/layout.md) |
| `has(name)` | `bool` | [`has`](Batch/has.md) |
| `field(name)` (2 overloads) | `const Series&` / `Series&` | [`field`](Batch/field.md) |
| `categoricals(name)` | `const std::vector<CategoricalVariable>&` | [`categoricals`](Batch/categoricals.md) |
| `fields()` | `const std::vector<BatchField>&` | [`fields`](Batch/fields.md) |
| `target()` | `const Series&` | [`target`](Batch/target.md) |
| `size()` | `std::int64_t` | [`size`](Batch/size.md) |
| `feature_width(name)` | `std::int64_t` | [`feature_width`](Batch/feature_width.md) |
| `set(name, values, categoricals = {})` | `void` | [`set`](Batch/set.md) |
| `set_target(target)` | `void` | [`set_target`](Batch/set_target.md) |

`BatchField` is a plain aggregate (`name`, `values`, `categoricals`) --
not separately documented; see [`fields`](Batch/fields.md)'s own page.

## Changelog

- **0.1** -- `Batch`: `Layout`-tagged field storage, named-field and
  target accessors, and categorical metadata per field.

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

Batch/Introduction
Batch/categoricals
Batch/feature_width
Batch/field
Batch/fields
Batch/has
Batch/layout
Batch/set
Batch/set_target
Batch/size
Batch/target
```
<!-- apiref:toctree:end -->

# `pluss::ai::ice::data::TimeSeriesDataSet` Introduction

## What `TimeSeriesDataSet` Is

`TimeSeriesDataSet` is a thin, windowed-layout-specific convenience
layer on top of [`DataSet`](../DataSet.md) -- it exists so forecasting
code never has to reach into a generic [`data::Batch`](../Batch.md) by
field name. [`from_dataframe`](from_dataframe.md) translates
[`TimeSeriesDataSetOptions`](../TimeSeriesDataSetOptions.md) into a
[`DataSpec`](../DataSpec.md), builds the wrapped `DataSet` exactly as
[`DataSet::from_frame`](../DataSet/from_frame.md) would, and then
converts its materialized batch into a typed
[`TimeSeriesBatch`](../TimeSeriesBatch.md) --
`static_inputs`/`encoder_inputs`/`decoder_inputs`/`encoder_target`/
`target` as named fields instead of string-keyed lookups. Every fact
documented for `DataSet`/`DataSpec` (gap-splitting windowing,
vocabulary fitting and reuse, the `Panel`-vs-`TimeSeries` layout
split) applies unchanged underneath.

## Two Ways In

[`from_dataframe`](from_dataframe.md) is the usual path -- hand it a
long-format `DataFrame` and
[`TimeSeriesDataSetOptions`](../TimeSeriesDataSetOptions.md), and it
does the windowing, the static/known/observed field piling, and the
categorical vocabulary fitting for you.
[`from_series`](from_series.md) is the escape hatch for a caller who
already has pre-windowed tensors (from a different pipeline, or a
windowing scheme `DataSpec` doesn't cover) and just wants to assemble
a `TimeSeriesDataSet`/[`Source`](../../source/Source.md) around them
directly -- it does no windowing and no vocabulary fitting of its own,
only auto-derives the `*_size` width fields when they're left at `0`.

## Related Pages

- [`DataSet`](../DataSet.md) -- the generic type this wraps; its own
  Introduction covers the no-train/valid/test-split design this
  inherits via [`source()`](source.md).
- [`TimeSeriesBatch`](../TimeSeriesBatch.md) -- what [`batch()`](batch.md)
  returns.
- [`TimeSeriesDataSetOptions`](../TimeSeriesDataSetOptions.md) -- what
  [`from_dataframe`](from_dataframe.md) reads.
- [`DataSpec`](../DataSpec.md#gaps-and-short-groups) -- the windowing
  rule `from_dataframe` applies.
- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- what
  [`vocabularies()`](vocabularies.md) returns.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="batch.html">
    <span class="label">Next</span>
    <span class="title">batch</span>
  </a>
</div>
<!-- apiref:nav:end -->

# `pluss::ai::ice::data::Batch` Introduction

## Two Ways A `data::Batch` Gets Built

Either hand-built directly -- a plain constructor plus
[`set`](set.md)/[`set_target`](set_target.md) calls, the shape
[`DataSetSource`](../../source/DataSetSource.md)'s own batches already
arrive in -- or materialized by
[`DataSet::from_frame`](../DataSet/from_frame.md)/
[`TimeSeriesDataSet::from_dataframe`](../TimeSeriesDataSet/from_dataframe.md)
from a `DataFrame` plus a [`DataSpec`](../DataSpec.md)/
[`TimeSeriesDataSetOptions`](../TimeSeriesDataSetOptions.md). Both
shapes produce the exact same type with the exact same accessor
surface; nothing downstream (a [`Source`](../../source/Source.md), a
`models_ts` catalog entry) needs to know which path built the batch it
is holding.

## Which Fields Exist Depends On `Layout` And `FieldSpec::role`

A `CrossSection` batch always has exactly one field,
`"features"` -- every `FeatureContinuous`/`FeatureCategorical` column
piled together along its last axis. A `Panel`/`TimeSeries` batch has up
to three windowed fields (`"static_inputs"`, `"encoder_inputs"`,
`"decoder_inputs"`), each present only if at least one
[`FieldSpec`](../FieldSpec.md) with a matching role was specified, plus
an unconditional `"encoder_target"` field -- see
[`fields`](fields.md)'s own Example 3 for a batch that ends up with
only two of those four possible fields. [`target`](target.md) itself is
never one of `fields()`'s own entries -- it is deliberately a separate
slot, set only by [`set_target`](set_target.md).

## Related Pages

- [`DataSet`](../DataSet.md) / [`TimeSeriesDataSet`](../TimeSeriesDataSet.md)
  -- the two materializers.
- [`FieldSpec`](../FieldSpec.md) -- the `role` that drives which field
  a column lands in.
- [`CategoricalVariable`](../CategoricalVariable.md) /
  [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- the
  categorical metadata [`categoricals`](categoricals.md) returns per
  field.
- [`Source`](../../source/Source.md) -- what iterates batches of this
  type, and converts each one to the core
  [`ice::Batch`](../../step/Batch.md) via
  [`transfer_batch`](../../source/Source/transfer_batch.md).

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="categoricals.html">
    <span class="label">Next</span>
    <span class="title">categoricals</span>
  </a>
</div>
<!-- apiref:nav:end -->

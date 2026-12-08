# `pluss::ai::ice::data::TimeSeriesBatch`

The static/encoder/decoder-shaped batch every `models_ts` catalog
entry's own `*Batch` type converts from -- constructible from a
[`data::Batch`](Batch.md), convertible back via
[`to_batch()`](TimeSeriesBatch/to_batch.md).
[`TimeSeriesDataSet::batch()`](TimeSeriesDataSet/batch.md) returns one;
it is also the type [`TimeSeriesDataSet::from_series`](TimeSeriesDataSet/from_series.md)
takes directly, for a caller that already has pre-windowed tensors.

## Signature

```cpp
pluss::ai::ice::data::TimeSeriesBatch::TimeSeriesBatch() = default;
explicit pluss::ai::ice::data::TimeSeriesBatch::TimeSeriesBatch(const pluss::ai::ice::data::Batch& batch);
```

## Construction

```cpp
const data::TimeSeriesBatch from_panel(dataset.batch());   // unpack a Panel/TimeSeries data::Batch

data::TimeSeriesBatch hand{};                                // or build one directly
hand.encoder_inputs = ...;
hand.decoder_inputs = ...;
hand.encoder_target = ...;
hand.target = ...;
```

The explicit constructor throws if `batch.layout()` is not `Panel`/
`TimeSeries`. `static_size`/`encoder_size`/`decoder_size` are read off
`batch.feature_width(...)` for whichever of `static_inputs`/
`encoder_inputs`/`decoder_inputs` are present; left at `0` for a field
that was never set.

## State

`static_inputs` / `encoder_inputs` / `decoder_inputs` / `encoder_target` / `target`
: The five `Series` fields -- see the same-named fields on
  [`data::Batch`](Batch.md) (`"static_inputs"`, `"encoder_inputs"`,
  `"decoder_inputs"`, `"encoder_target"`), plus the batch's own
  [`target()`](Batch/target.md). Any of the first three may be
  undefined, depending on which [`FieldSpec::role`](FieldSpec.md)s
  were present.

`static_size` / `encoder_size` / `decoder_size`
: How many variables are piled into each of the three windowed fields'
  own last axis -- `0` for one that is undefined.

`static_categoricals` / `encoder_categoricals` / `decoder_categoricals`
: The [`CategoricalVariable`](CategoricalVariable.md) lists for each
  field -- same contract as [`Batch::categoricals`](Batch/categoricals.md).

## Methods

| Method | Returns | Covered on |
| --- | --- | --- |
| `to_batch()` | `Batch` | [`to_batch`](TimeSeriesBatch/to_batch.md) |

## Changelog

- **0.1** -- `TimeSeriesBatch`: the static/encoder/decoder field set,
  constructible from and convertible to [`data::Batch`](Batch.md).

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

TimeSeriesBatch/Introduction
TimeSeriesBatch/to_batch
```
<!-- apiref:toctree:end -->

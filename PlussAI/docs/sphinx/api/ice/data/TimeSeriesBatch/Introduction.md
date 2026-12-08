# `pluss::ai::ice::data::TimeSeriesBatch` Introduction

## What `TimeSeriesBatch` Is

`TimeSeriesBatch` is a typed, named-field view over a `Panel`/
`TimeSeries`-layout [`data::Batch`](../Batch.md) -- the same five
tensors (`static_inputs`, `encoder_inputs`, `decoder_inputs`,
`encoder_target`, `target`) reachable generically via
[`Batch::field`](../Batch/field.md)/[`Batch::target`](../Batch/target.md),
but as named members instead of string-keyed lookups.
[`TimeSeriesDataSet`](../TimeSeriesDataSet.md) keeps one of these
alongside its own internal [`DataSet`](../DataSet.md), and every
`models_ts` catalog entry's own `*Batch` type is built by converting
from one -- see [`to_batch`](to_batch.md)'s own page for the reverse
direction, used when a `models_ts` entry needs to drop back down to the
generic [`Source`](../../source/Source.md) machinery.

## `from_series`'s Auto-Derivation

[`TimeSeriesDataSet::from_series`](../TimeSeriesDataSet/from_series.md)
is the one place a caller constructs a `TimeSeriesBatch` with
pre-windowed tensors already in hand, skipping `DataFrame`/`DataSpec`
entirely. `static_size`/`encoder_size`/`decoder_size` do not need to be
set by hand in that case -- left at `0`, `from_series` derives each one
from the corresponding tensor's own last-axis size.

## Related Pages

- [`data::Batch`](../Batch.md) -- the generic type this is built from/
  converts to.
- [`TimeSeriesDataSet`](../TimeSeriesDataSet.md) -- what
  [`batch()`](../TimeSeriesDataSet/batch.md) returns one of these from.
- [`CategoricalVariable`](../CategoricalVariable.md) -- the element
  type of `*_categoricals`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="to_batch.html">
    <span class="label">Next</span>
    <span class="title">to_batch</span>
  </a>
</div>
<!-- apiref:nav:end -->

# `pluss::ai::ice::data::DataSet` Introduction

## What `DataSet` Is

`DataSet` is the thin, generic layer between a `DataFrame` (or a
hand-built [`data::Batch`](../Batch.md)) and a
[`Source`](../../source/Source.md) -- it materializes exactly one
batch, once, and exists mainly to carry that batch plus whatever
[`CategoricalVocabulary`](../CategoricalVocabulary.md)s were fitted
building it. [`TimeSeriesDataSet`](../TimeSeriesDataSet.md) wraps one
internally for `Panel`/`TimeSeries` layout, adding windowed-specific
typed accessors (`TimeSeriesBatch`) on top; `DataSet` itself works for
any [`Layout`](../DataSpec.md), including plain `CrossSection` data
that never needs windowing at all.

## No Train/Valid/Test Split, By Design

A single `DataSet` has no notion of a validation or held-out split --
[`source()`](source.md) backs `learn`/`test`/`infer` all from the same
materialized batch, and `valid_batches` is always empty (see
[`source`'s own Example 2](source.md)). Build *separate* `DataSet`s
(one per role) and pass them to a hand-constructed
[`DataSetSource`](../../source/DataSetSource.md) directly for an
explicit multi-split flow -- `DataSet` itself stays deliberately
single-purpose.

## Related Pages

- [`Batch`](../Batch.md) -- what `batch()` returns.
- [`DataSpec`](../DataSpec.md) -- what `from_frame` reads.
- [`CategoricalVocabulary`](../CategoricalVocabulary.md) -- what
  `vocabularies()` returns.
- [`TimeSeriesDataSet`](../TimeSeriesDataSet.md) -- the windowed-layout
  convenience layer built on top of this.
- [`DataSetSource`](../../source/DataSetSource.md) -- what
  [`source()`](source.md) constructs.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="batch.html">
    <span class="label">Next</span>
    <span class="title">batch</span>
  </a>
</div>
<!-- apiref:nav:end -->

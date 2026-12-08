# `ice::data` Introduction

## What This Category Owns

`data` owns the dataset layer feeding every `models_ts`/`models_nlp`/
`models_rl` catalog entry: the `Layout`-tagged, categorical-aware
[`data::Batch`](Batch.md), the options types that describe how to get
one ([`FieldSpec`](FieldSpec.md)/[`WindowSpec`](WindowSpec.md)/
[`DataSpec`](DataSpec.md)/[`TimeSeriesDataSetOptions`](TimeSeriesDataSetOptions.md)),
the two materializers ([`DataSet`](DataSet.md)/
[`TimeSeriesDataSet`](TimeSeriesDataSet.md)), and the categorical
metadata types that travel alongside a batch
([`CategoricalVariable`](CategoricalVariable.md)/
[`CategoricalVocabulary`](CategoricalVocabulary.md)), plus the typed,
windowed-layout view [`TimeSeriesBatch`](TimeSeriesBatch.md) every
`models_ts` entry's own `*Batch` type converts from.

## Two Batch Types

There are two distinct `Batch` types in `ice`, and this family owns
only one of them. [`pluss::ai::ice::Batch`](../step/Batch.md) (the
"core `Batch`", covered under [`step`](../step.md)) is a flat, named-
field list -- `inputs`/`targets` plus whatever else a `Model::forward`/
`compute_loss` override reads by name -- and it is the *only* type the
training loop itself ever touches directly.
[`pluss::ai::ice::data::Batch`](Batch.md) (the "`data::Batch`", owned
by this family) is a richer, `Layout`-tagged type with per-field
[`CategoricalVariable`](CategoricalVariable.md) metadata -- what
[`DataSet`](DataSet.md)/[`TimeSeriesDataSet`](TimeSeriesDataSet.md)
materialize, and what every [`Source`](../source/Source.md)'s
`learn_batches`/`valid_batches`/`test_batches`/`infer_batches` vectors
actually hold.

The two never get confused in practice because they live on opposite
sides of one specific conversion:
[`Source::transfer_batch`](../source/Source/transfer_batch.md) is the
one place a `data::Batch` becomes a core `Batch`, picking whichever
named fields a `Model`/`Outline`'s own `StepContext` recipe asks for
out of the richer type and handing back the flat one `Coach`'s
training loop actually drives. Every page in this family says "core
`Batch`" or "`data::Batch`" explicitly rather than just "Batch" to
keep the two apart -- carry that same discipline into any new page
cross-linking the two.

## Reading Order

1. [`FieldSpec`](FieldSpec.md) / [`WindowSpec`](WindowSpec.md) -- the
   small building blocks a [`DataSpec`](DataSpec.md) is made of.
2. [`CategoricalVariable`](CategoricalVariable.md) /
   [`CategoricalVocabulary`](CategoricalVocabulary.md) -- the
   categorical metadata that travels with a batch.
3. [`Batch`](Batch.md) -- the materialized type itself, with the full
   accessor surface.
4. [`DataSpec`](DataSpec.md) -- what [`DataSet::from_frame`](DataSet/from_frame.md)
   reads.
5. [`DataSet`](DataSet.md) -- the generic materializer.
6. [`TimeSeriesBatch`](TimeSeriesBatch.md) -- the typed, windowed-layout
   view.
7. [`TimeSeriesDataSetOptions`](TimeSeriesDataSetOptions.md) /
   [`TimeSeriesDataSet`](TimeSeriesDataSet.md) -- the windowed-layout
   convenience layer most forecasting code actually calls.

## Related Pages

- [`source`](../source.md) -- `Source`/`DataSetSource`, what
  [`DataSet::source`](DataSet/source.md)/
  [`TimeSeriesDataSet::source`](TimeSeriesDataSet/source.md) build,
  and [`transfer_batch`](../source/Source/transfer_batch.md), the one
  conversion point between the two `Batch` types above.
- [`step`](../step.md) -- [`Batch`](../step/Batch.md), the core batch
  this family's type is never confused with.
- [`coach`](../coach.md) -- `Coach`, the usual consumer of the
  `Source` this family's types build.

# `classic::data` Introduction

## What This Family Owns

`data` owns exactly one boundary: turning something you already have — a
`pluss::Series`, or a `pluss::table::DataFrame` with named columns — into the
two value types every `classic` estimator actually consumes.

- [`FeatureBatch`](FeatureBatch.md) — a feature matrix plus its layout. Every
  `infer` / `map` call, and the feature half of every `learn` call.
- [`LabeledBatch`](LabeledBatch.md) — a `FeatureBatch` plus a target and
  optional weights. Every `learn` / `assess` call.

Neither type does any work on its own — no fitting, no transforming. They are
plain data, validated by `validate_features` / `validate_labeled` and built
either by hand or via the `*_from_dataframe` functions.

## The `DataFrame` Bridge

Real data usually starts as a table with named, possibly mixed-type columns —
not a pre-assembled numeric matrix. [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md)
and [`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) are that
bridge: given a [`DataFrameBatchOptions`](DataFrameBatchOptions.md) naming
which columns to use, they resolve numeric columns directly, cast temporal
columns to a numeric scale, and turn text columns into numbers according to a
chosen policy (`Reject`, `Drop`, `Hash`, or `Factorize`).

`Factorize` is the policy with a real lifecycle: it fits a
[`CategoryMap`](CategoryMap.md) — one code per distinct category — and that
map has to travel with the fitted estimator so inference encodes categories
exactly the way training did. Both `*_from_dataframe` functions take
`existing_categories` (reuse a previously-fit map) and
`fitted_categories_out` (capture a freshly-fit one) for exactly this purpose.

## Reading Order

1. [`FeatureBatch`](FeatureBatch.md) / [`LabeledBatch`](LabeledBatch.md) — the
   two value types, read first regardless of how you build them.
2. [`DataFrameBatchOptions`](DataFrameBatchOptions.md) — the configuration for
   the bridge functions.
3. [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) — read
   this one in full; `labeled_batch_from_dataframe` only adds the label/weight
   resolution on top.
4. [`CategoryMap`](CategoryMap.md) — once you have used `Factorize`, this is
   what you are holding onto between training and inference.

## Related Pages

- [`core`](../core.md) — `TrainOptions` / `InferOptions` / `AssessOptions`.
- [`estimators`](../estimators.md) — the consumers of `FeatureBatch` /
  `LabeledBatch`.
- [`prep`](../prep.md) — stateful transform stages, for encoding or imputation
  richer than a single `DataFrameBatchOptions` flag.

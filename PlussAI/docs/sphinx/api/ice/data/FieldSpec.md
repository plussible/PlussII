# `pluss::ai::ice::data::FieldSpec`

A named variable's `Role` (static/known/observed/feature x continuous/
categorical) within a [`DataSpec`](DataSpec.md)'s field list -- also
reachable as the `VariableSpec` alias in
[`TimeSeriesDataSetOptions::variables`](TimeSeriesDataSetOptions.md).
One `FieldSpec` per `DataFrame` column
[`DataSet::from_frame`](DataSet/from_frame.md)/
[`TimeSeriesDataSet::from_dataframe`](TimeSeriesDataSet/from_dataframe.md)
should materialize, naming both the column and how it participates in
the batch.

## Fields

### `name`

`std::string name`
: The `DataFrame` column this field reads from.

### `role`

`Role role`
: What this variable *is*, which both selects which layout(s) accept
  it and which materialized field it lands in:

  - `FeatureContinuous` / `FeatureCategorical` -- `CrossSection` layout
    only; every field with either role is piled together into the
    single `"features"` field (see
    [`field_names::features`](Batch.md)).
  - `StaticContinuous` / `StaticCategorical` -- `Panel`/`TimeSeries`
    layout; one value per window (the group's own constant), piled
    into `"static_inputs"`.
  - `KnownContinuous` / `KnownCategorical` -- `Panel`/`TimeSeries`
    layout; known for the whole window (both the lookback *and* the
    horizon -- for example a calendar feature), piled into **both**
    `"encoder_inputs"` and `"decoder_inputs"`.
  - `ObservedContinuous` / `ObservedCategorical` -- `Panel`/`TimeSeries`
    layout; only observed historically (not known ahead for the
    horizon), piled into `"encoder_inputs"` only.

  A `*Categorical` role fits a
  [`CategoricalVocabulary`](CategoricalVocabulary.md) the first time
  it is seen (or reuses one passed via
  [`DataSet::from_frame`](DataSet/from_frame.md)'s own
  `vocabularies_from` argument) and contributes a
  [`CategoricalVariable`](CategoricalVariable.md) entry to the owning
  field's own `categoricals` list.

## Guidance

Pick the role that matches what a real forecast call would actually
know at inference time, not just what the column happens to contain
historically: a weather observation is `Observed*` (only known up to
"now"), a calendar feature or a planned promotion is `Known*` (known
for the whole horizon in advance), and anything that never changes
within a group (a store ID, a product category) is `Static*`.
Misclassifying `Observed` data as `Known` leaks future information into
training; see
[`TimeSeriesDataSetOptions`'s own Guidance](TimeSeriesDataSetOptions.md)
for the full windowing picture this feeds into.

## See Also

- [`DataSpec::fields`](DataSpec.md) -- the list this type populates.
- [`TimeSeriesDataSetOptions::variables`](TimeSeriesDataSetOptions.md)
  -- the same type, under its `VariableSpec` alias.
- [`CategoricalVariable`](CategoricalVariable.md) /
  [`CategoricalVocabulary`](CategoricalVocabulary.md) -- what a
  `*Categorical` role produces.

# `pluss::ai::ice::data::CategoricalVariable`

Marks one 0-based variable slot within a covariate group as categorical,
and how many distinct category values it has. Shared across
[`data::Batch::categoricals`](Batch/categoricals.md), every `models_ts`
catalog entry's own `*_categoricals` fields, and
[`TimeSeriesBatch`](TimeSeriesBatch.md). Never constructed by calling
code in the ordinary `DataSet::from_frame`/
`TimeSeriesDataSet::from_dataframe` flow -- produced internally, one
per `*Categorical`-role [`FieldSpec`](FieldSpec.md), the first time a
categorical column is fitted.

## Fields

### `variable_index`

`std::int64_t variable_index = 0`
: The 0-based position of this variable *within its own covariate
  group* -- the pile order of `*Categorical`/`*Continuous` fields
  sharing the same materialized field (`"features"`,
  `"static_inputs"`, `"encoder_inputs"`, or `"decoder_inputs"`), not
  an index into the whole `DataFrame`.

### `cardinality`

`std::int64_t cardinality = 0`
: How many distinct category codes this variable can take, including
  the reserved unknown-category slot every
  [`CategoricalVocabulary`](CategoricalVocabulary.md) ends with -- so
  `cardinality` is always one more than the number of real category
  values the fitting data contained. An embedding table sized for this
  variable needs exactly `cardinality` rows.

## Guidance

Read `variable_index` together with the covariate group it came from
(`categoricals(field_name)`, or `*_categoricals` on a `models_ts`
batch) to know which slice of that group's last axis to look up an
embedding for -- see
[`Batch::categoricals`](Batch/categoricals.md)'s own worked example.

## See Also

- [`Batch::categoricals`](Batch/categoricals.md) -- the accessor that
  returns a list of these, per field.
- [`CategoricalVocabulary`](CategoricalVocabulary.md) -- the fitted
  name-to-category-string mapping `cardinality` is derived from.
- [`FieldSpec::role`](FieldSpec.md) -- the `*Categorical` roles that
  produce one of these.

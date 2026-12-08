# `pluss::ai::ice::data::TimeSeriesDataSetOptions`

Time index, group keys, target, per-variable roles (`VariableSpec`),
and encoder/decoder window lengths for
[`TimeSeriesDataSet::from_dataframe`](TimeSeriesDataSet/from_dataframe.md)
-- a smaller, `Panel`/`TimeSeries`-specific alternative to building a
[`DataSpec`](DataSpec.md) by hand; translated into one internally (see
[`TimeSeriesDataSet`'s own Introduction](TimeSeriesDataSet/Introduction.md)).

## Fields

### `time_idx`

`std::string time_idx`
: Same as [`DataSpec::time_key`](DataSpec.md).

### `group_ids`

`std::vector<std::string> group_ids = {}`
: Same as [`DataSpec::group_keys`](DataSpec.md) -- also what decides
  whether the resulting [`Batch::layout()`](Batch/layout.md) is
  `TimeSeries` (empty) or `Panel` (non-empty).

### `target`

`std::string target`
: Same as [`DataSpec::target`](DataSpec.md) -- required.

### `variables`

`std::vector<VariableSpec> variables = {}`
: Same type as [`DataSpec::fields`](DataSpec.md)
  (`VariableSpec`/`VariableKind` are aliases for
  [`FieldSpec`](FieldSpec.md)/`Role`), restricted in practice to the
  `Static*`/`Known*`/`Observed*` roles `Panel`/`TimeSeries` layout
  accepts.

### `encoder_length`

`std::int64_t encoder_length = 0`
: Same as [`WindowSpec::lookback`](WindowSpec.md).

### `decoder_length`

`std::int64_t decoder_length = 0`
: Same as [`WindowSpec::horizon`](WindowSpec.md).

### `cfg`

`Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU)`
: Same as [`DataSpec::cfg`](DataSpec.md).

## Guidance

Every field here maps one-to-one onto a [`DataSpec`](DataSpec.md)
field under a more domain-specific name
(`time_idx`/`encoder_length`/`decoder_length` instead of
`time_key`/`window.lookback`/`window.horizon`) -- see
[`DataSpec`'s own Guidance](DataSpec.md) and
[`FieldSpec`'s own Guidance](FieldSpec.md) for the underlying
`Static`/`Known`/`Observed` role distinction and the gap/short-group
windowing rule, both of which apply here unchanged.

## See Also

- [`TimeSeriesDataSet::from_dataframe`](TimeSeriesDataSet/from_dataframe.md)
  -- the only consumer.
- [`DataSpec`](DataSpec.md) -- the more general type this is
  translated into internally.
- [`FieldSpec`](FieldSpec.md) -- `VariableSpec`'s real type.

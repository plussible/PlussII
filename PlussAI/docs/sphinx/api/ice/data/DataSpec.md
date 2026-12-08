# `pluss::ai::ice::data::DataSpec`

Layout, time/group keys, target column, field roles, and window sizing
for [`DataSet::from_frame`](DataSet/from_frame.md).

## Fields

### `layout`

`Layout layout = Layout::CrossSection`
: Which kind of batch to build -- `CrossSection` (flat rows, no time
  dimension), `TimeSeries`/`Panel` (windowed; `Panel` with `group_keys`
  set, `TimeSeries` without -- though `from_frame` itself does not
  enforce that convention, only
  [`TimeSeriesDataSet`](TimeSeriesDataSet.md) does), or the declared
  but not-yet-implemented `Sequence`/`Trajectory` (`from_frame` throws
  for either).

### `time_key`

`std::string time_key = {}`
: The time-index column -- required (non-empty) for `Panel`/
  `TimeSeries` layout. Rows are sorted by `group_keys` then `time_key`
  before windowing; nothing is required to already be sorted in `df`.

### `group_keys`

`std::vector<std::string> group_keys = {}`
: Columns identifying which series a row belongs to -- windows are
  never built across a group boundary. Empty means every row belongs
  to the same single implicit group.

### `target`

`std::string target = {}`
: The label/target column -- required for `Panel`/`TimeSeries` layout;
  optional for `CrossSection` (an empty string leaves
  [`Batch::target`](Batch/target.md) undefined).

### `fields`

`std::vector<FieldSpec> fields = {}`
: Which `df` columns to materialize, and each one's role -- see
  [`FieldSpec::role`](FieldSpec.md) for the full role-to-field mapping.
  `CrossSection` layout requires every entry to be
  `FeatureContinuous`/`FeatureCategorical`; `Panel`/`TimeSeries`
  requires `Static*`/`Known*`/`Observed*` instead -- mixing the two
  families throws.

### `window`

`WindowSpec window = {}`
: `lookback`/`horizon` for `Panel`/`TimeSeries` layout -- see
  [`WindowSpec`](WindowSpec.md). Both required positive for that
  layout; ignored for `CrossSection`.

### `cfg`

`Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU)`
: The dtype/platform every materialized field and the target end up
  on.

## Gaps And Short Groups

A group's rows are split into separate contiguous runs wherever
`time_key` is not exactly `+1` from the previous row (within the same
group) -- a genuine gap in the time index, not just a sort artifact.
Each run independently contributes
`run_length - (lookback + horizon) + 1` windows if that is positive,
`0` otherwise -- so a run shorter than `lookback + horizon` (a "short
group", or the shorter side of a gap-split group) contributes nothing,
silently, rather than padding or erroring. A 15-row group split by a
gap into runs of 10 and 5, with `lookback + horizon = 12`, contributes
`0` windows from either run even though the group's own row count
(15) would have been enough if it were contiguous.

## Guidance

Build `fields` to match exactly what a real forecast call would know
at inference time -- see [`FieldSpec`'s own Guidance](FieldSpec.md) for
the `Known`/`Observed`/`Static` distinction this depends on. For
`CrossSection` data, `layout`/`time_key`/`group_keys`/`window` are all
irrelevant; only `target`/`fields`/`cfg` matter. Reach for
[`TimeSeriesDataSetOptions`](TimeSeriesDataSetOptions.md) instead of
building a `DataSpec` by hand for `Panel`/`TimeSeries` data -- it is the
same windowing underneath, translated from a smaller, more specific
field set (see
[`TimeSeriesDataSet::from_dataframe`](TimeSeriesDataSet/from_dataframe.md)).

## See Also

- [`DataSet::from_frame`](DataSet/from_frame.md) -- the only consumer.
- [`FieldSpec`](FieldSpec.md) / [`WindowSpec`](WindowSpec.md) -- the
  two nested types.
- [`TimeSeriesDataSetOptions`](TimeSeriesDataSetOptions.md) -- the
  `Panel`/`TimeSeries`-specific alternative this is translated from
  internally.

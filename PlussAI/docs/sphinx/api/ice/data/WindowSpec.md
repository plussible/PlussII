# `pluss::ai::ice::data::WindowSpec`

The lookback and horizon lengths for a windowed (`TimeSeries`/`Panel`
layout) [`DataSpec`](DataSpec.md).

## Fields

### `lookback`

`std::int64_t lookback = 0`
: How many contiguous historical rows each window's encoder side
  covers -- `0` is invalid for `Panel`/`TimeSeries` layout (required
  positive, checked by
  [`DataSet::from_frame`](DataSet/from_frame.md)).

### `horizon`

`std::int64_t horizon = 0`
: How many contiguous rows each window's decoder side (and target)
  covers, immediately following `lookback`. Also required positive for
  `Panel`/`TimeSeries` layout.

## Guidance

`lookback + horizon` is the minimum run length a group needs to
produce even one window -- a group with fewer contiguous, gap-free rows
than that contributes zero windows rather than a short/padded one (see
[`DataSpec`'s own Introduction](DataSpec.md#gaps-and-short-groups) for
exactly how a gap in the time index splits a group into separate runs).
Set `horizon` to how far ahead the model should actually forecast;
`lookback` is a tradeoff between more historical context per window and
fewer total windows for a fixed amount of data.

## See Also

- [`DataSpec::window`](DataSpec.md) -- the field this nests under.
- [`TimeSeriesDataSetOptions::encoder_length`/`decoder_length`](TimeSeriesDataSetOptions.md)
  -- the same two values, under `TimeSeriesDataSet`'s own naming.

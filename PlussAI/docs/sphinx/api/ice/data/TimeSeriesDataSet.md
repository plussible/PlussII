# `pluss::ai::ice::data::TimeSeriesDataSet`

A windowed-layout convenience wrapper around [`DataSet`](DataSet.md):
takes a long-format `DataFrame` plus
[`TimeSeriesDataSetOptions`](TimeSeriesDataSetOptions.md) (time index,
group keys, target, per-variable roles, encoder/decoder lengths), does
the `Panel`/`TimeSeries` windowing and vocabulary fitting, and exposes
the result as a typed [`TimeSeriesBatch`](TimeSeriesBatch.md) instead
of a generic [`data::Batch`](Batch.md).

## Signature

```cpp
[[nodiscard]] static pluss::ai::ice::data::TimeSeriesDataSet pluss::ai::ice::data::TimeSeriesDataSet::from_dataframe(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::TimeSeriesDataSetOptions& options);
[[nodiscard]] static pluss::ai::ice::data::TimeSeriesDataSet pluss::ai::ice::data::TimeSeriesDataSet::from_dataframe(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::TimeSeriesDataSetOptions& options,
    const pluss::ai::ice::data::TimeSeriesDataSet& vocabularies_from);
[[nodiscard]] static pluss::ai::ice::data::TimeSeriesDataSet pluss::ai::ice::data::TimeSeriesDataSet::from_series(
    pluss::ai::ice::data::TimeSeriesBatch batch);
```

Two factories, no public constructor -- a `TimeSeriesDataSet` is
always built through one of them.

## Construction

```cpp
data::TimeSeriesDataSetOptions options{};
options.time_idx = "t";
options.group_ids = {"group"};
options.target = "y";
options.variables = {{"region", data::VariableKind::StaticCategorical}};
options.encoder_length = 10;
options.decoder_length = 5;
options.cfg = f32;
const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);   // windowing + vocab fitting done for you

data::TimeSeriesBatch pre_windowed{};
pre_windowed.encoder_inputs = ...;
pre_windowed.decoder_inputs = ...;
pre_windowed.encoder_target = ...;
pre_windowed.target = ...;
const auto from_raw = data::TimeSeriesDataSet::from_series(pre_windowed); // caller already windowed it
```

## State

`batch()`
: The typed [`TimeSeriesBatch`](TimeSeriesBatch.md) this
  `TimeSeriesDataSet` materialized -- see
  [`batch`](TimeSeriesDataSet/batch.md).

`data()`
: The generic [`DataSet`](DataSet.md) wrapped internally -- see
  [`data`](TimeSeriesDataSet/data.md).

`vocabularies()`
: Every fitted [`CategoricalVocabulary`](CategoricalVocabulary.md) --
  see [`vocabularies`](TimeSeriesDataSet/vocabularies.md).

## Methods

| Method | Returns | Covered on |
| --- | --- | --- |
| `from_dataframe(df, options)` / `from_dataframe(df, options, vocabularies_from)` | `TimeSeriesDataSet` | [`from_dataframe`](TimeSeriesDataSet/from_dataframe.md) |
| `from_series(batch)` | `TimeSeriesDataSet` | [`from_series`](TimeSeriesDataSet/from_series.md) |
| `batch()` | `const TimeSeriesBatch&` | [`batch`](TimeSeriesDataSet/batch.md) |
| `data()` | `const DataSet&` | [`data`](TimeSeriesDataSet/data.md) |
| `size()` | `std::int64_t` | [`size`](TimeSeriesDataSet/size.md) |
| `source()` / `source(learn_plan, eval_plan)` | `std::unique_ptr<Source>` | [`source`](TimeSeriesDataSet/source.md) |
| `vocabularies()` | `const std::vector<CategoricalVocabulary>&` | [`vocabularies`](TimeSeriesDataSet/vocabularies.md) |

## Changelog

- **0.1** -- `TimeSeriesDataSet`: `from_dataframe`/`from_series`, the
  typed `batch()`, the wrapped `data()`, `size()`, `source()` for a
  single-split `Coach` run, and `vocabularies()`.

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

TimeSeriesDataSet/Introduction
TimeSeriesDataSet/batch
TimeSeriesDataSet/data
TimeSeriesDataSet/from_dataframe
TimeSeriesDataSet/from_series
TimeSeriesDataSet/size
TimeSeriesDataSet/source
TimeSeriesDataSet/vocabularies
TimeSeriesDataSetOptions
```
<!-- apiref:toctree:end -->

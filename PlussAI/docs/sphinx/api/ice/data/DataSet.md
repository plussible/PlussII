# `pluss::ai::ice::data::DataSet`

The generic tabular/panel dataset abstraction: built from a `DataFrame`
+ [`DataSpec`](DataSpec.md) (or an existing [`Batch`](Batch.md)),
materializes a [`data::Batch`](Batch.md) once, and hands out a
[`Source`](../source/Source.md) for training.

## Signature

```cpp
[[nodiscard]] static pluss::ai::ice::data::DataSet pluss::ai::ice::data::DataSet::from_frame(
    const pluss::table::DataFrame& df, const pluss::ai::ice::data::DataSpec& spec);
[[nodiscard]] static pluss::ai::ice::data::DataSet pluss::ai::ice::data::DataSet::from_batch(
    pluss::ai::ice::data::Batch batch, std::vector<pluss::ai::ice::data::CategoricalVocabulary> vocabularies = {});
```

Two factories, no public constructor -- a `DataSet` is always built
through one of them.

## Construction

```cpp
data::DataSpec spec{};
spec.layout = data::Layout::CrossSection;
spec.target = "label";
spec.fields = {{"city", data::Role::FeatureCategorical}, {"sales", data::Role::FeatureContinuous}};
spec.cfg = f32;
const auto dataset = data::DataSet::from_frame(df, spec);   // from a DataFrame + spec

data::Batch raw(data::Layout::CrossSection);
raw.set("features", x);
raw.set_target(y);
const auto from_raw = data::DataSet::from_batch(raw);        // from an already-built Batch
```

## State

`batch()`
: The one materialized [`data::Batch`](Batch.md) this `DataSet` holds
  -- see [`batch`](DataSet/batch.md).

`vocabularies()`
: Every fitted [`CategoricalVocabulary`](CategoricalVocabulary.md) --
  see [`vocabularies`](DataSet/vocabularies.md).

## Methods

| Method | Returns | Covered on |
| --- | --- | --- |
| `from_frame(df, spec)` / `from_frame(df, spec, vocabularies_from)` | `DataSet` | [`from_frame`](DataSet/from_frame.md) |
| `from_batch(batch, vocabularies = {})` | `DataSet` | [`from_batch`](DataSet/from_batch.md) |
| `batch()` | `const Batch&` | [`batch`](DataSet/batch.md) |
| `size()` | `std::int64_t` | [`size`](DataSet/size.md) |
| `source()` / `source(learn_plan, eval_plan)` | `std::unique_ptr<Source>` | [`source`](DataSet/source.md) |
| `vocabularies()` | `const std::vector<CategoricalVocabulary>&` | [`vocabularies`](DataSet/vocabularies.md) |

## Changelog

- **0.1** -- `DataSet`: `from_frame`/`from_batch`, the materialized
  `batch()`, `source()` for a single-split `Coach` run, and
  `vocabularies()`.

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

DataSet/Introduction
DataSet/batch
DataSet/from_batch
DataSet/from_frame
DataSet/size
DataSet/source
DataSet/vocabularies
```
<!-- apiref:toctree:end -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e431451d7acf -->
# `pluss::ai::ice::data::TimeSeriesDataSet::batch`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] const pluss::ai::ice::data::TimeSeriesBatch& pluss::ai::ice::data::TimeSeriesDataSet::batch() const noexcept;
```

## What It Does

Returns the typed [`TimeSeriesBatch`](../TimeSeriesBatch.md) this
`TimeSeriesDataSet` materialized -- the windowed-layout-specific view
([`static_inputs`](../TimeSeriesBatch.md)/`encoder_inputs`/
`decoder_inputs`/`encoder_target`/`target`, plus the `*_size` widths
and `*_categoricals` lists) built from the wrapped
[`DataSet::batch()`](../DataSet/batch.md) by both
[`from_dataframe`](from_dataframe.md) and
[`from_series`](from_series.md) at construction time.

## Parameters

None.

## Returns

`const TimeSeriesBatch&` -- a reference into this `TimeSeriesDataSet`;
valid as long as it is.

## Errors

None.

## Practical Examples

Three examples: `encoder_inputs`/`decoder_inputs`/`target` shapes for a
windowed `Panel` fit, the fitted `static_categoricals` entry for a
categorical static variable, and confirming a `from_series`-built
`TimeSeriesDataSet`'s own `batch()` carries the exact tensor that was
passed in.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const DataFrame df({
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0", "g0", "g1", "g1", "g1", "g1", "g1"}))},
      {"region",
       Shelf(pluss::make_note({"north", "north", "north", "north", "north", "south", "south", "south", "south", "south"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0, 4.0, 0.0, 1.0, 2.0, 3.0, 4.0}, f32))},
      {"position", Shelf(pluss::make_series({0.0, 0.25, 0.5, 0.75, 1.0, 0.0, 0.25, 0.5, 0.75, 1.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.variables = {
      {"region", data::VariableKind::StaticCategorical},
      {"position", data::VariableKind::KnownContinuous},
  };
  options.encoder_length = 2;
  options.decoder_length = 2;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  const auto& batch = dataset.batch();
  std::cout << "encoder_inputs: [" << batch.encoder_inputs.sizes()[0] << ", " << batch.encoder_inputs.sizes()[1]
             << ", " << batch.encoder_inputs.sizes()[2] << "]\n";
  std::cout << "decoder_inputs: [" << batch.decoder_inputs.sizes()[0] << ", " << batch.decoder_inputs.sizes()[1]
             << ", " << batch.decoder_inputs.sizes()[2] << "]\n";
  std::cout << "target: [" << batch.target.sizes()[0] << ", " << batch.target.sizes()[1] << "]\n";

  return 0;
}
```

Output

```text
encoder_inputs: [4, 2, 1]
decoder_inputs: [4, 2, 1]
target: [4, 2]
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const DataFrame df({
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0", "g1", "g1", "g1", "g1"}))},
      {"region", Shelf(pluss::make_note({"north", "north", "north", "north", "south", "south", "south", "south"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0, 0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.variables = {{"region", data::VariableKind::StaticCategorical}};
  options.encoder_length = 2;
  options.decoder_length = 1;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  const auto& batch = dataset.batch();
  std::cout << "static_categoricals.size() = " << batch.static_categoricals.size() << "\n";
  std::cout << "static_categoricals[0].variable_index = " << batch.static_categoricals[0].variable_index << "\n";
  std::cout << "static_categoricals[0].cardinality = " << batch.static_categoricals[0].cardinality << "\n";
  std::cout << "encoder_categoricals.empty() = " << batch.encoder_categoricals.empty() << "\n";

  return 0;
}
```

Output

```text
static_categoricals.size() = 1
static_categoricals[0].variable_index = 0
static_categoricals[0].cardinality = 3
encoder_categoricals.empty() = 1
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  data::TimeSeriesBatch built{};
  built.encoder_inputs = pluss::series::randn({4, 6, 2}, f32, 2ULL);
  built.decoder_inputs = pluss::series::randn({4, 3, 2}, f32, 3ULL);
  built.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
  built.target = pluss::series::randn({4, 3}, f32, 4ULL);

  const auto dataset = data::TimeSeriesDataSet::from_series(built);
  const double diff = dataset.batch().encoder_inputs.sub(built.encoder_inputs).abs().amax().item<double>();
  std::cout << "batch().encoder_inputs is the same tensor passed in, diff = " << diff << "\n";

  return 0;
}
```

Output

```text
batch().encoder_inputs is the same tensor passed in, diff = 0
```

## See Also

- [`TimeSeriesBatch`](../TimeSeriesBatch.md) -- the returned type's own
  full field-by-field reference.
- [`TimeSeriesBatch::to_batch`](../TimeSeriesBatch/to_batch.md) -- converts
  this back to a generic [`data::Batch`](../Batch.md).
- [`data`](data.md) -- the wrapped `DataSet`'s own, untyped
  `batch()`.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="data.html">
    <span class="label">Next</span>
    <span class="title">data</span>
  </a>
</div>
<!-- apiref:nav:end -->

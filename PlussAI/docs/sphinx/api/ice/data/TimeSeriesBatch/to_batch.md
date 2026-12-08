<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 97bcda24f9e9 -->
# `pluss::ai::ice::data::TimeSeriesBatch::to_batch`

[Back to `pluss::ai::ice::data::TimeSeriesBatch`](../TimeSeriesBatch.md)

## Signature

```cpp
[[nodiscard]] pluss::ai::ice::data::Batch pluss::ai::ice::data::TimeSeriesBatch::to_batch() const;
```

## What It Does

Converts back to a generic, `Panel`-layout [`data::Batch`](../Batch.md)
-- the inverse of the explicit `TimeSeriesBatch(const Batch&)`
constructor. Each of `static_inputs`/`encoder_inputs`/`decoder_inputs`
only becomes a field on the result if it is itself defined;
`encoder_target`/`target` are set unconditionally when defined.

## Parameters

None.

## Returns

`Batch` -- a fresh, `Panel`-layout `data::Batch`.

## Errors

None.

## Practical Examples

Three examples: round-tripping a `TimeSeriesDataSet`-materialized
batch's own `static_inputs` unchanged, an undefined field (never set
on the `TimeSeriesBatch`) simply absent from the result, and the row/
window count preserved through the conversion.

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
  const data::Batch roundtrip = dataset.batch().to_batch();
  const double diff = roundtrip.field(data::field_names::static_inputs)
                           .sub(dataset.data().batch().field(data::field_names::static_inputs))
                           .abs()
                           .amax()
                           .item<double>();
  std::cout << "to_batch() static_inputs diff = " << diff << "\n";

  return 0;
}
```

Output

```text
to_batch() static_inputs diff = 0
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  data::TimeSeriesBatch batch{};
  batch.encoder_inputs = pluss::series::randn({4, 6, 2}, f32, 2ULL);
  batch.decoder_inputs = pluss::series::randn({4, 3, 2}, f32, 3ULL);
  batch.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
  batch.target = pluss::series::randn({4, 3}, f32, 4ULL);
  // static_inputs deliberately left undefined.

  const data::Batch core = batch.to_batch();
  std::cout << "core.has(\"encoder_inputs\") = " << core.has(data::field_names::encoder_inputs) << "\n";
  std::cout << "core.has(\"static_inputs\") = " << core.has(data::field_names::static_inputs) << "\n";
  std::cout << "core.target().defined() = " << core.target().defined() << "\n";

  return 0;
}
```

Output

```text
core.has("encoder_inputs") = 1
core.has("static_inputs") = 0
core.target().defined() = 1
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
  data::TimeSeriesBatch batch{};
  batch.encoder_inputs = pluss::series::randn({4, 6, 2}, f32, 2ULL);
  batch.decoder_inputs = pluss::series::randn({4, 3, 2}, f32, 3ULL);
  batch.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
  batch.target = pluss::series::randn({4, 3}, f32, 4ULL);

  const data::Batch core = batch.to_batch();
  std::cout << "core.size() = " << core.size() << "\n";

  return 0;
}
```

Output

```text
core.size() = 4
```

## See Also

- [`TimeSeriesBatch`'s own constructor](../TimeSeriesBatch.md) -- the
  inverse direction.
- [`data::Batch`](../Batch.md) -- the full accessor surface on the
  returned value.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
</div>
<!-- apiref:nav:end -->

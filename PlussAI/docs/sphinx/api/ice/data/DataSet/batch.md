<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 17d7a90914f8 -->
# `pluss::ai::ice::data::DataSet::batch`

[Back to `pluss::ai::ice::data::DataSet`](../DataSet.md)

## Signature

```cpp
[[nodiscard]] const pluss::ai::ice::data::Batch& pluss::ai::ice::data::DataSet::batch() const noexcept;
```

## What It Does

Returns the materialized [`data::Batch`](../Batch.md) this `DataSet`
holds -- built once, at construction
([`from_frame`](from_frame.md)/[`from_batch`](from_batch.md)), never
recomputed.

## Parameters

None.

## Returns

`const Batch&` -- a reference into this `DataSet`'s own storage.

## Errors

None.

## Practical Examples

Three examples: reading a `CrossSection` batch back, confirming it is
exactly the batch [`from_batch`](from_batch.md) was given, and a
windowed `TimeSeries` batch's own fields.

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
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({10.0, 7.0, 13.0, 9.0}, f32))},
      {"label", Shelf(pluss::make_series({1.0, 0.0, 1.0, 0.0}, f32))},
  });
  data::DataSpec spec{};
  spec.layout = data::Layout::CrossSection;
  spec.target = "label";
  spec.fields = {
      {"city", data::Role::FeatureCategorical},
      {"sales", data::Role::FeatureContinuous},
  };
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "batch().layout() == CrossSection: " << (dataset.batch().layout() == data::Layout::CrossSection) << "\n";
  std::cout << "batch().has(\"features\") = " << dataset.batch().has(data::field_names::features) << "\n";

  return 0;
}
```

Output

```text
batch().layout() == CrossSection: 1
batch().has("features") = 1
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch raw(data::Layout::CrossSection);
  raw.set("features", pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f}, {2, 2}));
  raw.set_target(pluss::make_series({0.0f, 1.0f}, {2}));

  const auto dataset = data::DataSet::from_batch(raw);
  const double diff = dataset.batch()
                           .field("features")
                           .sub(raw.field("features"))
                           .abs()
                           .amax()
                           .item<double>();
  std::cout << "diff = " << diff << "\n";

  return 0;
}
```

Output

```text
diff = 0
```

### Example 3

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
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}, f32))},
  });

  data::DataSpec spec{};
  spec.layout = data::Layout::TimeSeries;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.window = {.lookback = 2, .horizon = 2};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "batch().has(\"encoder_target\") = " << dataset.batch().has(data::field_names::encoder_target) << "\n";
  std::cout << "batch().target().sizes().size() = " << dataset.batch().target().sizes().size() << "\n";

  return 0;
}
```

Output

```text
batch().has("encoder_target") = 1
batch().target().sizes().size() = 2
```

## See Also

- [`from_frame`](from_frame.md) / [`from_batch`](from_batch.md) --
  what builds this.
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
  <a class="next-link" href="from_batch.html">
    <span class="label">Next</span>
    <span class="title">from_batch</span>
  </a>
</div>
<!-- apiref:nav:end -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 270a9e94a8d2 -->
# `pluss::ai::ice::data::Batch::layout`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] pluss::ai::ice::data::Layout pluss::ai::ice::data::Batch::layout() const noexcept;
```

## What It Does

Returns the `Layout` this batch was constructed with -- fixed for the
object's lifetime, set once by the constructor and never changed by
[`set`](set.md)/[`set_target`](set_target.md). `CrossSection` batches
hold a single `"features"` field; `Panel`/`TimeSeries` batches hold up
to three windowed fields (`"static_inputs"`/`"encoder_inputs"`/
`"decoder_inputs"`) plus `"encoder_target"`, per
[`FieldSpec::role`](../FieldSpec.md). `Sequence`/`Trajectory` are
declared but not yet implemented by
[`DataSet::from_frame`](../DataSet/from_frame.md).

## Parameters

None.

## Returns

`Layout` -- one of `CrossSection`, `TimeSeries`, `Panel`, `Sequence`,
`Trajectory`.

## Errors

None.

## Practical Examples

Three examples: a hand-built batch's constructor-supplied layout, a
`TimeSeries`-layout batch from [`DataSet::from_frame`](../DataSet/from_frame.md),
and a `Panel`-layout batch (the same builder, selected by `DataSpec::layout`
directly rather than through [`TimeSeriesDataSet`](../TimeSeriesDataSet.md)).

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  std::cout << "layout() == CrossSection: " << (batch.layout() == data::Layout::CrossSection) << "\n";

  return 0;
}
```

Output

```text
layout() == CrossSection: 1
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

  data::DataSpec spec{};
  spec.layout = data::Layout::TimeSeries;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.fields = {{"region", data::Role::StaticCategorical}};
  spec.window = {.lookback = 2, .horizon = 1};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "layout() == TimeSeries: " << (dataset.batch().layout() == data::Layout::TimeSeries) << "\n";

  return 0;
}
```

Output

```text
layout() == TimeSeries: 1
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
  spec.layout = data::Layout::Panel;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.window = {.lookback = 2, .horizon = 1};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "layout() == Panel: " << (dataset.batch().layout() == data::Layout::Panel) << "\n";

  return 0;
}
```

Output

```text
layout() == Panel: 1
```

## See Also

- [`DataSpec::layout`](../DataSpec.md) -- what sets this on a
  `DataSet::from_frame`-materialized batch.
- [`TimeSeriesDataSet`](../TimeSeriesDataSet.md) -- always produces
  `TimeSeries` (no `group_ids`) or `Panel` (with `group_ids`).

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has.html">
    <span class="label">Previous</span>
    <span class="title">has</span>
  </a>
  <a class="next-link" href="set.html">
    <span class="label">Next</span>
    <span class="title">set</span>
  </a>
</div>
<!-- apiref:nav:end -->

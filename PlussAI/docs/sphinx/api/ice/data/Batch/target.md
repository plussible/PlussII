<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a88936855650 -->
# `pluss::ai::ice::data::Batch::target`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] const pluss::Series& pluss::ai::ice::data::Batch::target() const noexcept;
```

## What It Does

Returns the batch's target/label `Series` -- set via
[`set_target`](set_target.md), separate from the named field list
[`fields`](fields.md)/[`field`](field.md) cover. An undefined
(`Series::defined() == false`) target is a normal, expected state for
an inference-only batch that was never given one.

## Parameters

None.

## Returns

`const Series&` -- possibly undefined; check `.defined()` before use.

## Errors

None -- `noexcept`, never throws even when undefined.

## Practical Examples

Three examples: undefined before [`set_target`](set_target.md), defined
after, on a hand-built batch; a `CrossSection` batch's target shape from
[`DataSet::from_frame`](../DataSet/from_frame.md) -- flat `[N]`; and a
windowed layout's `[N, horizon]` shape, which itself collapses back to
flat `[N]` when `horizon == 1`.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  std::cout << "target().defined() before set_target: " << batch.target().defined() << "\n";

  batch.set_target(pluss::make_series({9.0f, 8.0f}, {2}));
  std::cout << "target().defined() after set_target:  " << batch.target().defined() << "\n";
  std::cout << "target():\n" << batch.target() << "\n";

  return 0;
}
```

Output

```text
target().defined() before set_target: 0
target().defined() after set_target:  1
target():
pluss::Series(shape=[2], strides=[1], dtype=float32, platform=cpu, numel=2, contiguous=true)
data=[9, 8]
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
  std::cout << "target().sizes().size() = " << dataset.batch().target().sizes().size() << "\n";
  std::cout << "target():\n" << dataset.batch().target() << "\n";

  return 0;
}
```

Output

```text
target().sizes().size() = 1
target():
pluss::Series(shape=[4], strides=[1], dtype=float32, platform=cpu, numel=4, contiguous=true)
data=[1, 0, 1, 0]
```

### Example 3

A windowed layout's target is `[N, horizon]` when `horizon > 1` -- one
row of `horizon`-many future values per window.
[`horizon == 1`](../WindowSpec.md) collapses to a flat `[N]` shape
instead, same as `CrossSection`'s own target.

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
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0", "g0"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0, 4.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}, f32))},
  });

  data::DataSpec spec{};
  spec.layout = data::Layout::TimeSeries;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.window = {.lookback = 2, .horizon = 2};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "target().sizes().size() = " << dataset.batch().target().sizes().size() << "\n";
  std::cout << "target():\n" << dataset.batch().target() << "\n";

  return 0;
}
```

Output

```text
target().sizes().size() = 2
target():
pluss::Series(shape=[2,2], strides=[2,1], dtype=float32, platform=cpu, numel=4, contiguous=true)
data=[[3, 4],
  [4, 5]]
```

## See Also

- [`set_target`](set_target.md) -- the only way this is set.
- [`fields`](fields.md) -- every *named* field, which `target` is
  deliberately separate from.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->

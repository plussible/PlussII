<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6fe05fcb9fda -->
# `pluss::ai::ice::data::DataSet::size`

[Back to `pluss::ai::ice::data::DataSet`](../DataSet.md)

## Signature

```cpp
[[nodiscard]] std::int64_t pluss::ai::ice::data::DataSet::size() const noexcept;
```

## What It Does

Returns `batch().size()` -- the row (or window) count. A thin
forward, kept as its own method so callers do not need to reach through
[`batch()`](batch.md) just to ask how many rows/windows a `DataSet`
holds.

## Parameters

None.

## Returns

`std::int64_t`.

## Errors

None.

## Practical Examples

Three examples: row count from a `CrossSection` fit, from
[`from_batch`](from_batch.md), and window count from a windowed
`TimeSeries` fit -- confirming each matches
[`batch().size()`](../Batch/size.md) exactly.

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
  std::cout << "size() = " << dataset.size() << "\n";
  std::cout << "size() == batch().size(): " << (dataset.size() == dataset.batch().size()) << "\n";

  return 0;
}
```

Output

```text
size() = 4
size() == batch().size(): 1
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
  raw.set("features", pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}, {3, 2}));
  raw.set_target(pluss::make_series({0.0f, 1.0f, 2.0f}, {3}));

  const auto dataset = data::DataSet::from_batch(raw);
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 3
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
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 1
```

## See Also

- [`Batch::size`](../Batch/size.md) -- what this forwards to.
- [`from_frame`](from_frame.md) / [`from_batch`](from_batch.md) --
  what builds the underlying batch.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_frame.html">
    <span class="label">Previous</span>
    <span class="title">from_frame</span>
  </a>
  <a class="next-link" href="source.html">
    <span class="label">Next</span>
    <span class="title">source</span>
  </a>
</div>
<!-- apiref:nav:end -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f304a188f327 -->
# `pluss::ai::ice::data::TimeSeriesDataSet::size`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] std::int64_t pluss::ai::ice::data::TimeSeriesDataSet::size() const noexcept;
```

## What It Does

Returns the window count -- forwards directly to
[`data().size()`](data.md), the wrapped [`DataSet`](../DataSet.md)'s
own `size()`. For [`from_dataframe`](from_dataframe.md) this is the
total number of sliding windows across every group, after gap
splitting and dropping groups too short for one window (see
[`DataSpec`'s own Gaps And Short Groups](../DataSpec.md#gaps-and-short-groups)).
For [`from_series`](from_series.md) it is simply the leading dimension
of whatever `encoder_inputs` tensor was passed in.

## Parameters

None.

## Returns

`std::int64_t`.

## Errors

None.

## Practical Examples

Three examples: the sliding-window-count formula for a single group,
`size()` matching `data().size()` exactly for a `from_series`-built
set, and the across-groups sum when every group contributes the same
number of windows.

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
  // One group, 6 rows, encoder_length=2, decoder_length=2 ->
  // windows = 6 - (2+2) + 1 = 3.
  const DataFrame df({
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0", "g0", "g0"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0, 4.0, 5.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.encoder_length = 2;
  options.decoder_length = 2;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 3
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
  batch.encoder_inputs = pluss::series::randn({7, 6, 2}, f32, 2ULL);
  batch.decoder_inputs = pluss::series::randn({7, 3, 2}, f32, 3ULL);
  batch.encoder_target = pluss::series::randn({7, 6}, f32, 4ULL);
  batch.target = pluss::series::randn({7, 3}, f32, 4ULL);

  const auto dataset = data::TimeSeriesDataSet::from_series(batch);
  // size() reads N off the leading dimension of encoder_inputs, same as
  // the wrapped DataSet's own size() does.
  std::cout << "size() == data().size(): " << (dataset.size() == dataset.data().size()) << "\n";
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() == data().size(): 1
size() = 7
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  // Two groups sharing the same window_length (2+2=4), 6 rows each ->
  // 3 windows/group * 2 groups = 6.
  std::vector<std::string> group_col{};
  std::vector<float> t_col{};
  std::vector<float> y_col{};
  for (std::int64_t g = 0; g < 2; ++g) {
    for (std::int64_t t = 0; t < 6; ++t) {
      group_col.push_back("g" + std::to_string(g));
      t_col.push_back(static_cast<float>(t));
      y_col.push_back(static_cast<float>(t));
    }
  }
  const DataFrame df({
      {"group", Shelf(pluss::make_note(group_col))},
      {"t", Shelf(pluss::make_series(t_col, {static_cast<std::int64_t>(t_col.size())}, f32))},
      {"y", Shelf(pluss::make_series(y_col, {static_cast<std::int64_t>(y_col.size())}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.group_ids = {"group"};
  options.target = "y";
  options.encoder_length = 2;
  options.decoder_length = 2;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 6
```

## See Also

- [`data`](data.md) -- what this forwards to.
- [`DataSpec`](../DataSpec.md#gaps-and-short-groups) -- the gap/
  short-group windowing rule behind the count.
- [`from_dataframe`](from_dataframe.md) -- the usual way windows get
  produced in the first place.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_series.html">
    <span class="label">Previous</span>
    <span class="title">from_series</span>
  </a>
  <a class="next-link" href="source.html">
    <span class="label">Next</span>
    <span class="title">source</span>
  </a>
</div>
<!-- apiref:nav:end -->

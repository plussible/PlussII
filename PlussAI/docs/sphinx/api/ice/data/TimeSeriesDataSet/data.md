<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8aa5c0f6c6c0 -->
# `pluss::ai::ice::data::TimeSeriesDataSet::data`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] const pluss::ai::ice::data::DataSet& pluss::ai::ice::data::TimeSeriesDataSet::data() const noexcept;
```

## What It Does

Returns the generic [`DataSet`](../DataSet.md) `TimeSeriesDataSet`
wraps internally. Every factory
([`from_dataframe`](from_dataframe.md), [`from_series`](from_series.md))
builds this `DataSet` first (via `DataSet::from_frame`/`from_batch`)
and derives [`batch()`](batch.md) from its own
[`DataSet::batch()`](../DataSet/batch.md) by converting it to a
[`TimeSeriesBatch`](../TimeSeriesBatch.md) -- `data()` is an escape
hatch to that underlying `DataSet` directly, for anything the typed
`TimeSeriesBatch` accessor doesn't expose (for example, calling
[`DataSet::source`](../DataSet/source.md) with a different
[`BatchPlan`](../../source/BatchPlan.md) pairing than
`TimeSeriesDataSet::source`'s own convenience overloads provide, though
in practice [`source`](source.md) already forwards to the exact same
method).

## Parameters

None.

## Returns

`const DataSet&` -- a reference into this `TimeSeriesDataSet`; valid
as long as it is.

## Errors

None.

## Practical Examples

Three examples: `data().batch()` carries the same `Panel` layout and
row count as `size()`, `data().vocabularies()` is the exact same list
[`vocabularies()`](vocabularies.md) returns, and a group-less fit's
`data()` reports `Layout::TimeSeries` rather than `Panel`.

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
  std::cout << "data().batch().layout() == Panel: " << (dataset.data().batch().layout() == data::Layout::Panel) << "\n";
  std::cout << "data().size() == size(): " << (dataset.data().size() == dataset.size()) << "\n";
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
data().batch().layout() == Panel: 1
data().size() == size(): 1
size() = 4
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
  std::cout << "vocabularies().size() == data().vocabularies().size(): "
            << (dataset.vocabularies().size() == dataset.data().vocabularies().size()) << "\n";
  std::cout << "data().vocabularies().front().variable_name = " << dataset.data().vocabularies().front().variable_name
            << "\n";

  return 0;
}
```

Output

```text
vocabularies().size() == data().vocabularies().size(): 1
data().vocabularies().front().variable_name = region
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
  // No group_ids -- a single-series fit, Layout::TimeSeries rather than Panel.
  const DataFrame df({
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}, f32))},
  });

  data::TimeSeriesDataSetOptions options{};
  options.time_idx = "t";
  options.target = "y";
  options.encoder_length = 2;
  options.decoder_length = 1;
  options.cfg = f32;

  const auto dataset = data::TimeSeriesDataSet::from_dataframe(df, options);
  std::cout << "data().batch().layout() == TimeSeries: " << (dataset.data().batch().layout() == data::Layout::TimeSeries)
            << "\n";

  return 0;
}
```

Output

```text
data().batch().layout() == TimeSeries: 1
```

## See Also

- [`DataSet`](../DataSet.md) -- the returned type's own full surface.
- [`batch`](batch.md) -- the typed `TimeSeriesBatch` view derived from
  `data().batch()`.
- [`source`](source.md) -- forwards directly to `data().source(...)`.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="batch.html">
    <span class="label">Previous</span>
    <span class="title">batch</span>
  </a>
  <a class="next-link" href="from_dataframe.html">
    <span class="label">Next</span>
    <span class="title">from_dataframe</span>
  </a>
</div>
<!-- apiref:nav:end -->

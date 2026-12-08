<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b326406bc7b1 -->
# `pluss::ai::ice::data::TimeSeriesDataSet::source`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] std::unique_ptr<pluss::ai::ice::Source> pluss::ai::ice::data::TimeSeriesDataSet::source() const;
[[nodiscard]] std::unique_ptr<pluss::ai::ice::Source> pluss::ai::ice::data::TimeSeriesDataSet::source(
    const pluss::ai::ice::BatchPlan& learn_plan, const pluss::ai::ice::BatchPlan& eval_plan) const;
```

## What It Does

Forwards directly to [`data().source(learn_plan, eval_plan)`](../DataSet/source.md)
-- `TimeSeriesDataSet` adds no behavior of its own here, only the
typed [`batch()`](batch.md) construction happens at factory time.
Every fact documented for [`DataSet::source`](../DataSet/source.md)
applies unchanged: the same materialized batch backs
`learn_batches`/`test_batches`/`infer_batches` at once,
`valid_batches` is always empty, and `learn_plan` governs
`learn_batches` independently of `eval_plan`.

## Parameters

`const BatchPlan& learn_plan`
: Governs `learn_batches` only. Defaults to `BatchPlan{}` (one batch,
  unshuffled) on the no-argument overload.

`const BatchPlan& eval_plan`
: Governs `test_batches` and `infer_batches` alike.

## Returns

`std::unique_ptr<Source>` -- owning; the returned
[`DataSetSource`](../../source/DataSetSource.md) holds its own copy,
independent of this `TimeSeriesDataSet`'s lifetime.

## Errors

None directly -- whatever the constructed `DataSetSource`'s own
[`prepare`](../../source/Source/prepare.md) throws, later.

## Practical Examples

Three examples: the default no-argument overload's learn/test-from-
one-batch behavior with `valid_batches` empty, `learn_plan` chunking
`learn_batches` independently of `eval_plan`, and the returned
`Source` outliving the `TimeSeriesDataSet` it was built from.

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
  const auto source = dataset.source();
  source->prepare();
  std::cout << "learn_batches().size() = " << source->learn_batches().size() << "\n";
  std::cout << "valid_batches().size() = " << source->valid_batches().size() << "\n";
  std::cout << "test_batches().size() = " << source->test_batches().size() << "\n";

  return 0;
}
```

Output

```text
learn_batches().size() = 1
valid_batches().size() = 0
test_batches().size() = 1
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
  batch.encoder_inputs = pluss::series::randn({6, 4, 2}, f32, 2ULL);
  batch.decoder_inputs = pluss::series::randn({6, 2, 2}, f32, 3ULL);
  batch.encoder_target = pluss::series::randn({6, 4}, f32, 4ULL);
  batch.target = pluss::series::randn({6, 2}, f32, 4ULL);
  const auto dataset = data::TimeSeriesDataSet::from_series(batch);

  const auto source = dataset.source(ice::BatchPlan{.batch_size = 2}, ice::BatchPlan{});
  source->prepare();
  std::cout << "learn_batches().size() = " << source->learn_batches().size() << "\n";
  std::cout << "test_batches().size() = " << source->test_batches().size() << "\n";

  return 0;
}
```

Output

```text
learn_batches().size() = 3
test_batches().size() = 1
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>
#include <memory>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  std::unique_ptr<ice::Source> source;
  {
    data::TimeSeriesBatch batch{};
    batch.encoder_inputs = pluss::series::randn({4, 6, 2}, f32, 2ULL);
    batch.decoder_inputs = pluss::series::randn({4, 3, 2}, f32, 3ULL);
    batch.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
    batch.target = pluss::series::randn({4, 3}, f32, 4ULL);
    const auto dataset = data::TimeSeriesDataSet::from_series(batch);
    source = dataset.source();
    // `dataset` goes out of scope right here -- the returned Source
    // holds its own copy and does not depend on it.
  }
  source->prepare();
  std::cout << "learn_batches().size() after dataset's own scope ends = " << source->learn_batches().size() << "\n";

  return 0;
}
```

Output

```text
learn_batches().size() after dataset's own scope ends = 1
```

## See Also

- [`DataSet::source`](../DataSet/source.md) -- the exact method this
  forwards to; every documented fact there applies unchanged here.
- [`DataSetSource`](../../source/DataSetSource.md) -- what gets
  constructed.
- [`BatchPlan`](../../source/BatchPlan.md) -- the two arguments.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
  <a class="next-link" href="vocabularies.html">
    <span class="label">Next</span>
    <span class="title">vocabularies</span>
  </a>
</div>
<!-- apiref:nav:end -->

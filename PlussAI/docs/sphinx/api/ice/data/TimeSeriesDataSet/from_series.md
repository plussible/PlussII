<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cc2455a78cfe -->
# `pluss::ai::ice::data::TimeSeriesDataSet::from_series`

[Back to `pluss::ai::ice::data::TimeSeriesDataSet`](../TimeSeriesDataSet.md)

## Signature

```cpp
[[nodiscard]] static pluss::ai::ice::data::TimeSeriesDataSet pluss::ai::ice::data::TimeSeriesDataSet::from_series(
    pluss::ai::ice::data::TimeSeriesBatch batch);
```

## What It Does

The escape hatch for callers who do their own windowing instead of
going through [`from_dataframe`](from_dataframe.md) -- builds a
`TimeSeriesDataSet` directly from an already-windowed
[`TimeSeriesBatch`](../TimeSeriesBatch.md) the caller assembled by
hand. Requires `encoder_inputs`, `decoder_inputs`, `encoder_target`,
and `target` to already be defined on `batch` (`static_inputs` stays
optional); auto-derives any of `static_size`/`encoder_size`/
`decoder_size` left at its default `0` from the corresponding
tensor's own trailing dimension (`static_inputs`/`encoder_inputs`/
`decoder_inputs`' last size, respectively) -- `static_size` is only
derived when `static_inputs` is itself defined, otherwise it stays
`0`. Internally converts `batch` back to a generic
[`data::Batch`](../Batch.md) via
[`TimeSeriesBatch::to_batch`](../TimeSeriesBatch/to_batch.md) and
builds the wrapped [`DataSet`](../DataSet.md) via
[`DataSet::from_batch`](../DataSet/from_batch.md) -- so no
`CategoricalVocabulary` fitting happens here; set
`static_categoricals`/`encoder_categoricals`/`decoder_categoricals` on
`batch` directly if the data has any, and this `TimeSeriesDataSet`'s
own [`vocabularies()`](vocabularies.md) stays empty regardless.

## Parameters

`TimeSeriesBatch batch`
: Taken by value. The already-windowed batch; see above for which
  fields are required.

## Returns

[`TimeSeriesDataSet`](../TimeSeriesDataSet.md).

## Errors

Throws if `encoder_inputs`, `decoder_inputs`, `encoder_target`, or
`target` is left undefined on `batch`.

## Practical Examples

Three examples: auto-deriving all three size fields from tensor shapes
when left at `0`, the required-field check throwing when
`decoder_inputs` is left undefined, and `static_size` staying `0` when
`static_inputs` itself is never set.

### Example 1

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
  batch.static_inputs = pluss::series::randn({4, 3}, f32, 1ULL);
  batch.encoder_inputs = pluss::series::randn({4, 6, 2}, f32, 2ULL);
  batch.decoder_inputs = pluss::series::randn({4, 3, 2}, f32, 3ULL);
  batch.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
  batch.target = pluss::series::randn({4, 3}, f32, 4ULL);
  // static_size/encoder_size/decoder_size deliberately left at 0 -- derived below.

  const auto dataset = data::TimeSeriesDataSet::from_series(batch);
  std::cout << "size() = " << dataset.size() << "\n";
  std::cout << "batch().static_size = " << dataset.batch().static_size << "\n";
  std::cout << "batch().encoder_size = " << dataset.batch().encoder_size << "\n";
  std::cout << "batch().decoder_size = " << dataset.batch().decoder_size << "\n";

  return 0;
}
```

Output

```text
size() = 4
batch().static_size = 3
batch().encoder_size = 2
batch().decoder_size = 2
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
  // decoder_inputs deliberately left undefined -- from_series() requires it.
  batch.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
  batch.target = pluss::series::randn({4, 3}, f32, 4ULL);

  bool threw = false;
  try {
    const auto dataset = data::TimeSeriesDataSet::from_series(batch);
    static_cast<void>(dataset);
  } catch (const std::exception&) {
    threw = true;
  }
  std::cout << "threw without decoder_inputs = " << threw << "\n";

  return 0;
}
```

Output

```text
threw without decoder_inputs = 1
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
  // static_inputs left undefined entirely -- static_size stays 0, not derived.
  batch.encoder_inputs = pluss::series::randn({4, 6, 2}, f32, 2ULL);
  batch.decoder_inputs = pluss::series::randn({4, 3, 2}, f32, 3ULL);
  batch.encoder_target = pluss::series::randn({4, 6}, f32, 4ULL);
  batch.target = pluss::series::randn({4, 3}, f32, 4ULL);

  const auto dataset = data::TimeSeriesDataSet::from_series(batch);
  std::cout << "batch().static_inputs.defined() = " << dataset.batch().static_inputs.defined() << "\n";
  std::cout << "batch().static_size = " << dataset.batch().static_size << "\n";

  return 0;
}
```

Output

```text
batch().static_inputs.defined() = 0
batch().static_size = 0
```

## See Also

- [`TimeSeriesBatch`](../TimeSeriesBatch.md) -- the parameter type,
  field by field.
- [`from_dataframe`](from_dataframe.md) -- the usual way a
  `TimeSeriesDataSet` is built, with windowing and vocabulary fitting
  done for you.
- [`DataSet::from_batch`](../DataSet/from_batch.md) -- what this
  delegates to internally.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_dataframe.html">
    <span class="label">Previous</span>
    <span class="title">from_dataframe</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->

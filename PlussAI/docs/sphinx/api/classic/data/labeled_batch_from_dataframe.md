# `pluss::ai::classic::labeled_batch_from_dataframe`

`labeled_batch_from_dataframe` is
[`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) plus a
label column, and optionally a sample-weight column — the one call that turns
a `DataFrame` into the [`LabeledBatch`](LabeledBatch.md) every `learn`
signature taking a `DataFrame` source ultimately builds internally. Everything
about column resolution, temporal handling, and the `Factorize` category-map
lifecycle is identical to `feature_batch_from_dataframe` — see that page for
the full treatment; this page covers what is different: the label and weight
columns.

## Signature

```cpp
classic::StatusOr<classic::LabeledBatch> classic::labeled_batch_from_dataframe(
    const pluss::table::DataFrame& frame,
    const classic::DataFrameBatchOptions& options,
    const classic::CategoryMaps* existing_categories = nullptr,
    classic::CategoryMaps* fitted_categories_out = nullptr);
```

Note the one signature difference from `feature_batch_from_dataframe`:
`options` has **no default** here. A `LabeledBatch` without a resolved label
is not a meaningful default to fall back to, so the compiler requires you to
supply `options` (and, inside it, a real `label_feature`) explicitly.

## What It Does

Builds the same numeric `FeatureBatch` conversion
[`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) does, and
additionally resolves `options.label_feature` (and, if set,
`options.sample_weight_feature`) into the label/weight vectors a
`LabeledBatch` carries. The result is the single call every `DataFrame`-
taking `learn` overload ultimately reduces to internally, ready to fit an
estimator on directly.

## Parameters

`frame`
: The source table.

`options` (`classic::DataFrameBatchOptions`, required — no default)
: Must set `feature_names` and `label_feature`; `sample_weight_feature` is
  optional. See [`DataFrameBatchOptions`](DataFrameBatchOptions.md).

`existing_categories` (`const CategoryMaps*`, default `nullptr`)
: Same reuse contract as
  [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md#parameters) —
  only relevant when `options.note_policy == DataNotePolicy::Factorize`.

`fitted_categories_out` (`CategoryMaps*`, default `nullptr`)
: Same capture contract as `feature_batch_from_dataframe`.

## Returns

A `StatusOr<LabeledBatch>` — on success, `.features` holds the same
`FeatureBatch` `feature_batch_from_dataframe` would build from the same
`options`, `.y` holds the resolved `label_feature` column, and
`.sample_weights` holds the resolved `sample_weight_feature` column if one was
named (otherwise undefined).

## Errors

- Every error `feature_batch_from_dataframe` can raise for the feature
  columns.
- `Status::invalid_argument` — `options.label_feature` is `std::nullopt`, or
  names a column the `frame` does not have.
- `Status::invalid_argument` — `options.sample_weight_feature` is set but
  names a column the `frame` does not have.

## Practical Examples

### Example 1

The plain path: features plus a label column, no weights.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const DataFrame frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0, 2.5}, {4}, f64))},
      {"balance", Shelf(pluss::make_series({0.4, 0.6, 0.8, 1.0}, {4}, f64))},
      {"default", Shelf(pluss::make_series({0.0, 0.0, 1.0, 1.0}, {4}, f64))},
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "balance"};
  options.label_feature = "default";

  const cls::StatusOr<cls::LabeledBatch> made = cls::labeled_batch_from_dataframe(frame, options);
  std::cout << "made.ok() = " << std::boolalpha << made.ok() << "\n";
  std::cout << "has_labels()  = " << made.value().has_labels() << "\n";
  std::cout << "has_weights() = " << made.value().has_weights() << "\n";
  std::cout << "y = " << made.value().y << "\n";

  return 0;
}
```

Output

```text
made.ok() = true
has_labels()  = true
has_weights() = false
y = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[0, 0, 1, 1]
```

### Example 2

Adding a `sample_weight_feature` — the resolved `sample_weights` lines up with
`y` one-to-one.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const DataFrame frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0, 2.5}, {4}, f64))},
      {"default", Shelf(pluss::make_series({0.0, 0.0, 1.0, 1.0}, {4}, f64))},
      {"importance", Shelf(pluss::make_series({1.0, 5.0, 1.0, 1.0}, {4}, f64))},
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income"};
  options.label_feature = "default";
  options.sample_weight_feature = "importance";

  const cls::StatusOr<cls::LabeledBatch> made = cls::labeled_batch_from_dataframe(frame, options);
  std::cout << "has_weights() = " << std::boolalpha << made.value().has_weights() << "\n";
  std::cout << "sample_weights = " << made.value().sample_weights << "\n";

  return 0;
}
```

Output

```text
has_weights() = true
sample_weights = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[1, 5, 1, 1]
```

### Example 3

Two failure modes: no `label_feature` set, and a `label_feature` naming a
column the frame does not have.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const DataFrame frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0}, {3}, f64))},
      {"default", Shelf(pluss::make_series({0.0, 1.0, 1.0}, {3}, f64))},
  });

  cls::DataFrameBatchOptions no_label{};
  no_label.feature_names = {"income"};
  const cls::StatusOr<cls::LabeledBatch> s1 = cls::labeled_batch_from_dataframe(frame, no_label);
  std::cout << "no label_feature: ok = " << std::boolalpha << s1.ok() << ", message = \""
            << s1.status().message << "\"\n";

  cls::DataFrameBatchOptions bad_label{};
  bad_label.feature_names = {"income"};
  bad_label.label_feature = "does_not_exist";
  const cls::StatusOr<cls::LabeledBatch> s2 = cls::labeled_batch_from_dataframe(frame, bad_label);
  std::cout << "unknown label_feature: ok = " << s2.ok() << ", message = \"" << s2.status().message << "\"\n";

  return 0;
}
```

Output

```text
no label_feature: ok = false, message = "DataFrame labeled adapter requires DataFrameBatchOptions.label_feature."
unknown label_feature: ok = false, message = "DataFrame labeled adapter cannot find label feature 'does_not_exist'."
```

## Changelog

- **0.1** — label and sample-weight column resolution on top of
  `feature_batch_from_dataframe`'s feature resolution.

## See Also

- [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) — the
  feature-only sibling; the full `Factorize` category-map lesson lives there.
- [`DataFrameBatchOptions`](DataFrameBatchOptions.md) — every field this
  function reads.
- [`LabeledBatch`](LabeledBatch.md) — the returned value.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

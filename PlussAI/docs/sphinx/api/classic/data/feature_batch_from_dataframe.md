# `pluss::ai::classic::feature_batch_from_dataframe`

`feature_batch_from_dataframe` turns a `pluss::table::DataFrame` into a
[`FeatureBatch`](FeatureBatch.md) — the one place a table with named columns
becomes the numeric matrix an estimator actually fits or predicts from. Its
sibling [`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) does
the same thing plus a label (and optional weight) column.

## Signature

```cpp
classic::StatusOr<classic::FeatureBatch> classic::feature_batch_from_dataframe(
    const pluss::table::DataFrame& frame,
    const classic::DataFrameBatchOptions& options = {},
    const classic::CategoryMaps* existing_categories = nullptr,
    classic::CategoryMaps* fitted_categories_out = nullptr);
```

## What It Does

Reads the columns named in `options.feature_names` out of `frame`,
converts each one to numeric form (factorizing categoricals, encoding
temporal/text columns as configured), and assembles the result into a
single [`FeatureBatch`](FeatureBatch.md) laid out the way an estimator
expects. This is the boundary between table-shaped data (named columns,
mixed types) and the plain numeric matrix every `classic` estimator
actually consumes.

## Parameters

`frame`
: The source table. Only the columns named in `options.feature_names` are
  read; every other column is ignored.

`options` (`classic::DataFrameBatchOptions`, default `{}`)
: Which columns, and how to handle temporal / text columns among them. See
  [`DataFrameBatchOptions`](DataFrameBatchOptions.md) for every field.

`existing_categories` (`const CategoryMaps*`, default `nullptr`)
: Only consulted when `options.note_policy == DataNotePolicy::Factorize`.
  `nullptr` (the default): every `Factorize` column fits a fresh
  [`CategoryMap`](CategoryMap.md) from whatever categories this call's `frame`
  happens to contain. Non-null: for each `Factorize` column present in the
  map, reuse its exact codes instead of fitting fresh — this is what keeps
  training and inference consistent. A column named in `feature_names` but
  absent from `*existing_categories` still fits fresh.

`fitted_categories_out` (`CategoryMaps*`, default `nullptr`)
: Non-null: every `Factorize` column that fit fresh (had no entry in
  `existing_categories`) has its newly-fit `CategoryMap` written here, keyed
  by column name. Capture this at training time so you have something to pass
  as `existing_categories` on every later call. `nullptr` (the default):
  fitted maps are computed and used but not returned — fine for a one-shot
  call, wrong for anything you will later run inference against.

## Returns

A `StatusOr<FeatureBatch>` — `.value()` on success is a `FeatureBatch` with
`layout` copied from `options.layout` and `x` holding every named feature
column, in `options.feature_names` order.

## Errors

- `Status::invalid_argument` — `options.feature_names` is empty, or names a
  column the `frame` does not have.
- `Status::invalid_argument` — a named column is text (`Note`) and
  `options.note_policy == DataNotePolicy::Reject` (the default).
- `Status::invalid_argument` — `options.factorize_unknown_categorical ==
  UnknownCategoryPolicy::Error` and a `Factorize` column, read against a
  supplied `existing_categories` map, contains a category the map has no code
  for.

## Practical Examples

### Example 1

The plain path — a handful of numeric columns, defaults everywhere else.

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
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64))},  // deliberately not selected
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "balance"};

  const cls::StatusOr<cls::FeatureBatch> made = cls::feature_batch_from_dataframe(frame, options);
  std::cout << "made.ok() = " << std::boolalpha << made.ok() << "\n";
  std::cout << "feature_count() = " << made.value().feature_count() << "  (id was excluded)\n";
  std::cout << "sample_count()  = " << made.value().sample_count() << "\n";

  const cls::DataFrameBatchOptions bad_column{};  // feature_names left empty
  const cls::StatusOr<cls::FeatureBatch> rejected = cls::feature_batch_from_dataframe(frame, bad_column);
  std::cout << "empty feature_names ok = " << rejected.ok() << "\n";

  return 0;
}
```

Output

```text
made.ok() = true
feature_count() = 2  (id was excluded)
sample_count()  = 4
empty feature_names ok = true
```

### Example 2

The `Factorize` round trip: fit fresh at "training" time, capture the map,
then reuse it at "inference" time so the same category gets the same code
both times — the lifecycle every consumer of a `Factorize` column must
follow.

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

  const DataFrame train_frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0, 2.5}, {4}, f64))},
      {"region", Shelf(pluss::make_note({"north", "south", "north", "east"}))},
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "region"};
  options.note_policy = cls::DataNotePolicy::Factorize;

  cls::CategoryMaps fitted{};
  const cls::StatusOr<cls::FeatureBatch> train_batch =
      cls::feature_batch_from_dataframe(train_frame, options, /*existing_categories=*/nullptr, &fitted);
  std::cout << "train_batch.ok() = " << std::boolalpha << train_batch.ok() << "\n";
  std::cout << "fitted categories for 'region': ";
  for (const std::string& category : fitted.at("region").categories) std::cout << category << " ";
  std::cout << "\n";
  std::cout << "train x =\n" << train_batch.value().x << "\n";

  // A later, unrelated frame -- different row order, same category set.
  const DataFrame infer_frame({
      {"income", Shelf(pluss::make_series({3.0, 1.8}, {2}, f64))},
      {"region", Shelf(pluss::make_note({"south", "north"}))},
  });
  const cls::StatusOr<cls::FeatureBatch> infer_batch =
      cls::feature_batch_from_dataframe(infer_frame, options, &fitted, /*fitted_categories_out=*/nullptr);
  std::cout << "infer_batch.ok() = " << infer_batch.ok() << "\n";
  std::cout << "infer x =\n" << infer_batch.value().x << "\n";

  return 0;
}
```

Output

```text
train_batch.ok() = true
fitted categories for 'region': east north south 
train x =
pluss::Series(shape=[4,2], strides=[2,1], dtype=float64, platform=cpu, numel=8, contiguous=true)
data=[[1, 1],
  [1.5, 2],
  [2, 1],
  [2.5, 0]]
infer_batch.ok() = true
infer x =
pluss::Series(shape=[2,2], strides=[2,1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[[3, 2],
  [1.8, 1]]
```

### Example 3

An unseen category at reuse time, under each of the three
`factorize_unknown_categorical` policies.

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

  const DataFrame train_frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0}, {3}, f64))},
      {"region", Shelf(pluss::make_note({"north", "south", "north"}))},
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "region"};
  options.note_policy = cls::DataNotePolicy::Factorize;

  cls::CategoryMaps fitted{};
  cls::feature_batch_from_dataframe(train_frame, options, nullptr, &fitted);

  // "west" never appeared during training.
  const DataFrame surprise_frame({
      {"income", Shelf(pluss::make_series({2.2}, {1}, f64))},
      {"region", Shelf(pluss::make_note({"west"}))},
  });

  for (auto [name, policy] : {std::pair{"Error", cls::UnknownCategoryPolicy::Error},
                              std::pair{"MissingBucket", cls::UnknownCategoryPolicy::MissingBucket},
                              std::pair{"Ignore", cls::UnknownCategoryPolicy::Ignore}}) {
    cls::DataFrameBatchOptions probe = options;
    probe.factorize_unknown_categorical = policy;
    const cls::StatusOr<cls::FeatureBatch> result =
        cls::feature_batch_from_dataframe(surprise_frame, probe, &fitted, nullptr);
    std::cout << name << ": ok = " << std::boolalpha << result.ok();
    if (!result.ok()) {
      std::cout << ", message = \"" << result.status().message << "\"";
    } else {
      std::cout << ", region code = " << result.value().x;
    }
    std::cout << "\n";
  }

  return 0;
}
```

Output

```text
Error: ok = false, message = "DataFrame feature 'region' saw category "west" that was not present when Factorize was fit."
MissingBucket: ok = true, region code = pluss::Series(shape=[1,2], strides=[2,1], dtype=float64, platform=cpu, numel=2, contiguous=true)
data=[[2.2, 2]]
Ignore: ok = true, region code = pluss::Series(shape=[1,2], strides=[2,1], dtype=float64, platform=cpu, numel=2, contiguous=true)
data=[[2.2, nan]]
```

## Changelog

- **0.1** — numeric/temporal/text column resolution, the `Factorize`
  fit/reuse round trip via `existing_categories` / `fitted_categories_out`.

## See Also

- [`DataFrameBatchOptions`](DataFrameBatchOptions.md) — every field this
  function reads.
- [`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) — the
  same resolution plus a label / weight column.
- [`CategoryMap`](CategoryMap.md) — the type `fitted_categories_out` fills.
- [`FeatureBatch`](FeatureBatch.md) — the returned value.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

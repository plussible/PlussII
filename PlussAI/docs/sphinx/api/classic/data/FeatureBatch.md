# `pluss::ai::classic::FeatureBatch`

`FeatureBatch` is the input every estimator's `learn` / `infer` / `map` call
ultimately consumes: a rank-2 feature matrix (`x`) plus a flag saying which
axis holds the samples (`layout`). It carries no labels — for supervised
training you pair it with a target `Series` inside a
[`LabeledBatch`](LabeledBatch.md), which holds a `FeatureBatch` as its
`features` member.

`FeatureBatch` is a plain value type: two public fields, no hidden state, no
owning behavior beyond whatever `Series` itself owns. You build one either by
hand (setting `.x` directly) or via [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md)
when your data starts life in a `DataFrame`.

## Signature

```cpp
bool classic::FeatureBatch::defined() const noexcept;
std::int64_t classic::FeatureBatch::feature_count() const noexcept;
std::int64_t classic::FeatureBatch::sample_count() const noexcept;

classic::Status classic::validate_features(const classic::FeatureBatch& batch);
```

## Construction

The two ordinary paths:

- **By hand**, for a `Series` you already hold (a raw array, a result of some
  other computation): `FeatureBatch{}` then assign `.x` (and `.layout` if it is
  not row-major).
- **From a `DataFrame`**, via [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md),
  which also resolves categorical columns and hands back a `StatusOr<FeatureBatch>`
  instead of a bare value, since column resolution can fail.

A default-constructed `FeatureBatch{}` has `x` undefined and
`layout = Rows`; `.defined()` is `false` until `.x` is assigned a real
`Series`.

## State

`x` — `Series`
: The feature matrix. Rank must be at least 2 — even a single feature column
  needs an explicit `[n_samples, 1]` (or `[1, n_samples]` under `Columns`
  layout) shape, not a bare rank-1 `[n_samples]` vector. `Series::undefined()`
  (the default) means "no batch yet".

`layout` — `ObservationLayout`
: `Rows` (the default): `x.sizes().front()` is the sample count,
  `x.sizes().back()` is the feature count. `Columns`: the reverse — samples
  along the last axis. Every example on this reference uses `Rows`; set
  `Columns` only when the `Series` you already have is naturally
  feature-major and transposing it would be wasted work.

## Methods

`defined()`
: `true` once `.x` holds a real `Series`. The cheapest possible "has this been
  built yet" check.

`feature_count()`
: The number of features per sample, reading `.x.sizes()` according to
  `.layout`. `0` if `.x` is undefined or rank-0.

`sample_count()`
: The number of samples, the complementary axis to `feature_count()`. `0` if
  `.x` is undefined or rank-0.

`validate_features(batch)` (free function, not a method)
: The same shape checks `learn`/`infer` run internally before touching the
  data, exposed so you can call them yourself: `.defined()` must be `true`,
  `.x` must be rank >= 2, and both `sample_count()` and `feature_count()` must
  be positive. Returns a `Status` — `Status::invalid_argument` for an
  undefined `x`, `Status::shape_mismatch` for a rank or empty-axis problem,
  `Status::success()` otherwise.

## Practical Examples

### Example 1

Building a `FeatureBatch` by hand from a `Series` you already have, in both
layouts, and reading `sample_count()` / `feature_count()` back.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  // 4 samples, 3 features, row-major.
  const pluss::Series rows = pluss::make_series(
      {1.0, 2.0, 3.0,
       4.0, 5.0, 6.0,
       7.0, 8.0, 9.0,
       10.0, 11.0, 12.0},
      {12}, f64).reshape({4, 3});

  cls::FeatureBatch row_major{};
  row_major.x = rows;
  row_major.layout = cls::ObservationLayout::Rows;
  std::cout << "row_major.defined()      = " << std::boolalpha << row_major.defined() << "\n";
  std::cout << "row_major.sample_count()  = " << row_major.sample_count() << "\n";
  std::cout << "row_major.feature_count() = " << row_major.feature_count() << "\n";

  // The transpose of the same data, column-major -- same samples/features.
  const pluss::Series cols = pluss::make_series(
      {1.0, 4.0, 7.0, 10.0,
       2.0, 5.0, 8.0, 11.0,
       3.0, 6.0, 9.0, 12.0},
      {12}, f64).reshape({3, 4});
  cls::FeatureBatch col_major{};
  col_major.x = cols;
  col_major.layout = cls::ObservationLayout::Columns;
  std::cout << "col_major.sample_count()  = " << col_major.sample_count() << "\n";
  std::cout << "col_major.feature_count() = " << col_major.feature_count() << "\n";

  const cls::FeatureBatch empty{};
  std::cout << "empty.defined() = " << empty.defined() << "\n";

  return 0;
}
```

Output

```text
row_major.defined()      = true
row_major.sample_count()  = 4
row_major.feature_count() = 3
col_major.sample_count()  = 4
col_major.feature_count() = 3
empty.defined() = false
```

### Example 2

`validate_features` catches the shape problems `learn`/`infer` would
otherwise fail on internally — an undefined batch and a rank-1 batch.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const cls::FeatureBatch undefined{};
  const cls::Status s1 = cls::validate_features(undefined);
  std::cout << "undefined: ok = " << std::boolalpha << s1.ok() << ", message = \"" << s1.message << "\"\n";

  cls::FeatureBatch rank1{};
  rank1.x = pluss::make_series({1.0, 2.0, 3.0}, {3}, f64);  // missing the feature axis
  const cls::Status s2 = cls::validate_features(rank1);
  std::cout << "rank1:     ok = " << s2.ok() << ", message = \"" << s2.message << "\"\n";

  cls::FeatureBatch valid{};
  valid.x = pluss::make_series({1.0, 2.0, 3.0}, {3}, f64).reshape({3, 1});
  const cls::Status s3 = cls::validate_features(valid);
  std::cout << "valid:     ok = " << s3.ok() << "\n";

  return 0;
}
```

Output

```text
undefined: ok = false, message = "FeatureBatch.x must be a defined Series."
rank1:     ok = false, message = "FeatureBatch.x must be rank >= 2."
valid:     ok = true
```

### Example 3

The realistic path: a `FeatureBatch` produced by
[`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) rather than
built by hand, then handed straight to `infer`.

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
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "balance"};

  const cls::StatusOr<cls::FeatureBatch> made = cls::feature_batch_from_dataframe(frame, options);
  std::cout << "made.ok() = " << std::boolalpha << made.ok() << "\n";
  std::cout << "sample_count()  = " << made.value().sample_count() << "\n";
  std::cout << "feature_count() = " << made.value().feature_count() << "\n";

  return 0;
}
```

Output

```text
made.ok() = true
sample_count()  = 4
feature_count() = 2
```

## Changelog

- **0.1** — `x` + `layout`, `defined()` / `sample_count()` / `feature_count()`,
  `validate_features`.

## See Also

- [`LabeledBatch`](LabeledBatch.md) — a `FeatureBatch` plus a target `Series`.
- [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) — build
  one from a `DataFrame`.
- [`estimators`](../estimators.md) — every `learn` / `infer` / `assess`
  signature that takes a `FeatureBatch` or `LabeledBatch`.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

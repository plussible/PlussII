# `pluss::ai::classic::LabeledBatch`

`LabeledBatch` is [`FeatureBatch`](FeatureBatch.md) plus the two things
supervised learning adds: a target `Series` (`y`) and optional per-sample
weights. Every `learn(const LabeledBatch&, ...)` overload across `classic`
takes one — it is the single supervised-input shape, whether the estimator is
a classifier, a regressor, or a `Flow` with a final model attached.

## Signature

```cpp
bool classic::LabeledBatch::has_labels() const noexcept;
bool classic::LabeledBatch::has_weights() const noexcept;

classic::Status classic::validate_labeled(const classic::LabeledBatch& batch);
```

## Construction

Same two paths as `FeatureBatch`: assign `.features.x` (and `.y`) directly, or
build one from a `DataFrame` with
[`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md), which
resolves the label (and optional weight) column alongside the features in one
call.

## State

`features` — `FeatureBatch`
: The feature matrix and its layout — see [`FeatureBatch`](FeatureBatch.md).

`y` — `Series`
: The target, length `features.sample_count()`. For classification, class
  labels (not necessarily `0`/`1` — a binary family accepts any two distinct
  values, a multiclass family any set of distinct values). For regression, a
  continuous value per sample. Undefined (the default) means no label —
  `has_labels()` is `false` and any `learn` call requiring a label rejects
  the batch.

`sample_weights` — `Series`
: Optional per-sample weight, same length as `y` when defined. Undefined (the
  default) weights every sample equally. Distinct from and multiplicative
  with `TrainOptions::sample_weights` — see
  [`balance::resolve_training_weights`](../balance/resolve_weight_plan.md) for
  exactly how the two combine.

## Methods

`has_labels()`
: `true` once `.y` holds a real `Series`.

`has_weights()`
: `true` once `.sample_weights` holds a real `Series`.

`validate_labeled(batch)` (free function, not a method)
: Runs `validate_features(batch.features)` first, then checks `.y` is defined
  and its length matches `features.sample_count()`, and — if `.sample_weights`
  is defined — that its length matches too. The same checks `learn`/`assess`
  perform internally, exposed for you to call ahead of time.

## Practical Examples

### Example 1

Building a `LabeledBatch` by hand — with and without sample weights — and
reading `has_labels()` / `has_weights()` back.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  cls::LabeledBatch unweighted{};
  unweighted.features.x = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64).reshape({4, 1});
  unweighted.y = pluss::make_series({0.0, 0.0, 1.0, 1.0}, {4}, f64);
  std::cout << "unweighted.has_labels() = " << std::boolalpha << unweighted.has_labels() << "\n";
  std::cout << "unweighted.has_weights() = " << unweighted.has_weights() << "\n";

  cls::LabeledBatch weighted = unweighted;
  weighted.sample_weights = pluss::make_series({1.0, 1.0, 1.0, 3.0}, {4}, f64);
  std::cout << "weighted.has_weights() = " << weighted.has_weights() << "\n";

  const cls::LabeledBatch empty{};
  std::cout << "empty.has_labels() = " << empty.has_labels() << "\n";

  return 0;
}
```

Output

```text
unweighted.has_labels() = true
unweighted.has_weights() = false
weighted.has_weights() = true
empty.has_labels() = false
```

### Example 2

`validate_labeled` on a length-mismatched label and a valid batch.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  cls::LabeledBatch mismatched{};
  mismatched.features.x = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64).reshape({4, 1});
  mismatched.y = pluss::make_series({0.0, 1.0, 1.0}, {3}, f64);  // 3 labels, 4 samples
  const cls::Status s1 = cls::validate_labeled(mismatched);
  std::cout << "mismatched: ok = " << std::boolalpha << s1.ok() << ", message = \"" << s1.message << "\"\n";

  cls::LabeledBatch no_label{};
  no_label.features.x = pluss::make_series({1.0, 2.0}, {2}, f64).reshape({2, 1});
  const cls::Status s2 = cls::validate_labeled(no_label);
  std::cout << "no_label:   ok = " << s2.ok() << ", message = \"" << s2.message << "\"\n";

  cls::LabeledBatch valid{};
  valid.features.x = pluss::make_series({1.0, 2.0}, {2}, f64).reshape({2, 1});
  valid.y = pluss::make_series({0.0, 1.0}, {2}, f64);
  const cls::Status s3 = cls::validate_labeled(valid);
  std::cout << "valid:      ok = " << s3.ok() << "\n";

  return 0;
}
```

Output

```text
mismatched: ok = false, message = "LabeledBatch.y length must match sample count."
no_label:   ok = false, message = "LabeledBatch.y must be a defined Series."
valid:      ok = true
```

### Example 3

The realistic path: a `LabeledBatch` produced by
[`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md), fed
straight into `learn`.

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
  std::cout << "has_labels() = " << made.value().has_labels() << "\n";

  cls::LinearFamilyOptions linear{};
  linear.objective = cls::LinearObjective::Logistic;  // classification needs Logistic or Hinge
  cls::StatusOr<std::unique_ptr<cls::ClassifierBase>> classifier =
      cls::make_classifier(cls::ModelSpec{cls::TaskKind::Classification, cls::ModelFamily::Linear, linear});
  const cls::Status learned = classifier.value()->learn(made.value());
  std::cout << "learned.ok() = " << learned.ok() << "\n";

  return 0;
}
```

Output

```text
made.ok() = true
has_labels() = true
learned.ok() = true
```

## Changelog

- **0.1** — `features` + `y` + `sample_weights`, `has_labels()` /
  `has_weights()`, `validate_labeled`.

## See Also

- [`FeatureBatch`](FeatureBatch.md) — the unlabeled half.
- [`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) — build
  one from a `DataFrame`.
- [`estimators`](../estimators.md) — `learn(const LabeledBatch&, ...)`.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

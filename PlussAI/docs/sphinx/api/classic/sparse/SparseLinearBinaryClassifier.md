# `pluss::ai::classic::SparseLinearBinaryClassifier`

A binary logistic classifier fit directly on a sparse matrix. It solves the
same regularized logistic problem as the dense linear classifier, with
Newton steps whose linear systems are solved by conjugate gradients from
products with the sparse matrix, so a sparse fit and a dense fit of the same
rows reach the same coefficients (contrast
[`online::OnlineLinearClassifier`](../online/OnlineLinearClassifier.md)'s
incremental, decaying-rate fit). Unlike every batch estimator under
[`estimators`](../estimators.md), it takes no `ModelSpec` and is
constructed with no options at all — a
[`LinearFamilyOptions`](../families/LinearFamilyOptions.md) is supplied
fresh to each `learn` call instead of being fixed at construction.

## Signature

```cpp
classic::SparseLinearBinaryClassifier();  // no options -- see learn()

bool classic::SparseLinearBinaryClassifier::trained() const noexcept;
std::int64_t classic::SparseLinearBinaryClassifier::feature_count() const noexcept;

classic::Status classic::SparseLinearBinaryClassifier::learn(
    const classic::SparseTripletMatrix& x,
    const pluss::Series& y,
    const classic::TrainOptions& options = {},
    const classic::LinearFamilyOptions& linear_options = {});
classic::Status classic::SparseLinearBinaryClassifier::learn(
    const classic::SparseCsrMatrix& x,
    const pluss::Series& y,
    const classic::TrainOptions& options = {},
    const classic::LinearFamilyOptions& linear_options = {});

classic::StatusOr<pluss::Series> classic::SparseLinearBinaryClassifier::infer_scores(
    const classic::SparseTripletMatrix& x) const;
classic::StatusOr<pluss::Series> classic::SparseLinearBinaryClassifier::infer_scores(
    const classic::SparseCsrMatrix& x) const;
classic::StatusOr<pluss::Series> classic::SparseLinearBinaryClassifier::infer(
    const classic::SparseTripletMatrix& x, const classic::InferOptions& options = {}) const;
classic::StatusOr<pluss::Series> classic::SparseLinearBinaryClassifier::infer(
    const classic::SparseCsrMatrix& x, const classic::InferOptions& options = {}) const;
classic::StatusOr<pluss::Series> classic::SparseLinearBinaryClassifier::assess(
    const classic::SparseTripletMatrix& x, const pluss::Series& y, const classic::AssessOptions& options = {}) const;
classic::StatusOr<pluss::Series> classic::SparseLinearBinaryClassifier::assess(
    const classic::SparseCsrMatrix& x, const pluss::Series& y, const classic::AssessOptions& options = {}) const;

classic::StatusOr<std::vector<pluss::Series>> classic::SparseLinearBinaryClassifier::dump_state() const;
classic::Status classic::SparseLinearBinaryClassifier::load_state(
    /* a range of pluss::Series -- pass a std::vector<Series> or braced list */ state);
```

Every `learn`/`infer_scores`/`infer`/`assess` overload above exists twice
— once taking a [`SparseTripletMatrix`](SparseTripletMatrix.md) (which it
converts internally via
[`sparse_triplet_to_csr`](make_sparse_triplet.md)), once taking a
[`SparseCsrMatrix`](SparseCsrMatrix.md) directly (skipping that
conversion). Both forms of a given call produce identical results — see
[Example 2](#example-2).

## Construction

`SparseLinearBinaryClassifier()` takes no arguments and never fails —
there are no options fixed at construction the way
[`online::OnlineLinearClassifier`](../online/OnlineLinearClassifier.md)'s
constructor takes an
[`OnlineLinearOptions`](../online/OnlineLinearOptions.md). Every `learn`
call supplies its own `LinearFamilyOptions` instead. When none is passed,
`sparse_logistic_options()` is used: the logistic objective with the default
L2 penalty. Three of its fields are used:

- `regularization` / `regularization_strength` — `None` or an L2 penalty on
  the non-intercept coefficients (see [Example 5](#example-5)). `L1` and
  `Elastic` are refused with `Status::not_implemented`.
- `objective` — must be `Logistic`. Any other value is refused with
  `Status::not_implemented` (see [Example 3](#example-3)).
- `fit_intercept` — `false` fits the model through the origin, exactly as
  the dense classifier does (see [Example 4](#example-4)).

`elastic_l1_ratio` and `robust_transition` are not used. The `TrainOptions`
fields `sample_weights`, `class_weight`, `calibration`, parameter bounds and
`balance` are refused with `Status::not_implemented`.

## State

`trained()` — `bool`
: `true` once `learn` has succeeded. Every other method except the
  constructor and `load_state` requires this.

`feature_count()` — `std::int64_t`
: The column count `learn` (or `load_state`) established — every later
  `infer`/`assess` call's matrix must have exactly this many columns.

The fitted bias-plus-weight vector itself is private, read back only
through `infer`/`infer_scores`/`assess`/`dump_state`.

## Methods

`learn(x, y, options = {}, linear_options = {})`
: Minimizes the mean logistic loss plus `0.5 * regularization_strength`
  times the squared non-intercept coefficients, from zero coefficients, by
  Newton steps. It runs up to `options.max_iterations` steps and stops once
  the largest coefficient change or the change in the objective is no more
  than `options.tolerance`. `y` must hold exactly two distinct values: the
  smaller is the negative class and the larger the positive class, and
  predictions carry those original values in `y`'s own dtype — see
  [Example 6](#example-6). A `y` with one value, or with three or more, is
  refused (use [`SparseLinearMultiClassifier`](SparseLinearMultiClassifier.md)
  for more than two). `options.max_iterations` must be `> 0` and
  `options.tolerance` must be `> 0`. Resets all fitted state — a second
  `learn` call discards the first fit entirely.

`infer_scores(x)`
: The raw linear score (`bias + weights · x`, no sigmoid) for each row —
  unbounded, not a probability.

`infer(x, options = {})`
: The positive class value where `sigmoid(score) >= options.positive_threshold`,
  otherwise the negative class value, in the dtype `y` had at `learn`.
  `options.positive_threshold` must lie in `[0, 1]`; a value outside that
  range is rejected. See [Example 7](#example-7).

`assess(x, y, options = {})`
: Scores the predictions against `y`, which must hold exactly the two
  values seen at `learn` (the larger is the positive class); any other
  value is rejected. The metrics are the ones the dense classifier's `assess`
  computes, from the same probabilities, with `Precision`, `Recall`,
  `Sensitivity`, `F1`, `Specificity`, `GeometricMean` and `BalanceQuality`
  taken for the positive class. `options.positive_threshold` sets the
  cut. `options.metrics` empty (the default) requests `{Accuracy}`. A
  regression metric is rejected with `Status::invalid_argument` — see
  [Example 10](#example-10). `options.sample_weights` is not used and is
  refused with `Status::not_implemented`.

`loss_history()`
: The objective after each Newton step of the last `learn` call, in order. Its length is the number of steps the fit took, which is less than `options.max_iterations` when the tolerance stopped it early. Empty before `learn` and after a failed `learn`. See [Example 11](#example-11).

`dump_state()` / `load_state(state)`
: `[metadata, weights]` — `metadata` is `[trained flag, feature_count,
  negative label, positive label, label dtype]`;
  `weights` is the bias-plus-coefficient vector, length
  `feature_count() + 1`. See [Example 9](#example-9) for a round trip.

## Errors

- `learn`: `options.max_iterations <= 0` or `options.tolerance <= 0` —
  `Status::invalid_argument`.
- `learn`: `y` undefined, its length not matching the row count, non-finite,
  or not holding exactly two distinct values —
  `Status::invalid_argument` / `Status::shape_mismatch`.
- `learn`: `linear_options.objective` other than `Logistic`, `L1` or
  `Elastic` regularization, or a `TrainOptions` field this class does not
  use (`sample_weights`, `class_weight`, `calibration`, parameter bounds,
  `balance`) — `Status::not_implemented`.
- `learn`: the fit diverges (non-finite loss or coefficients, typically
  from ill-conditioned data) — `Status::numerical_failure`.
- `infer_scores` / `infer` / `assess`: called before a successful `learn`
  — `Status::precondition`.
- `infer_scores` / `infer` / `assess`: the matrix's column count does not
  match `feature_count()` — `Status::shape_mismatch`.
- `infer`: `options.positive_threshold` outside `[0, 1]` —
  `Status::invalid_argument`.
- `assess`: `y` undefined, its length not matching the row count, holding a
  value `learn` did not see, or a regression metric requested —
  `Status::invalid_argument` / `Status::shape_mismatch`.
- `assess`: `options.sample_weights` set — `Status::not_implemented`.
- `load_state`: fewer than 2 tensors, or a coefficient-vector length that
  does not match the stored `feature_count` — `Status::invalid_argument` /
  `Status::shape_mismatch`.

## Practical Examples

The full `learn`/`infer_scores`/`infer`/`assess` lifecycle, the
`SparseCsrMatrix` overload proven identical to the `SparseTripletMatrix`
one, an `objective` the class cannot fit being refused, `fit_intercept`
changing the fit, L2 regularization shrinking the fit and `L1` being
refused, labels that are not `0` and `1` coming back as they were given,
`infer`'s `positive_threshold` range check, an error roundup, a
`dump_state`/`load_state` round trip, and a regression metric being
refused.

### Example 1

Four rows, two features standing in for two vocabulary terms — rows
dominated by feature `0` are one class, rows dominated by feature `1` are
the other.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier model;
  const cls::Status learned = model.learn(x, y);
  std::cout << "learn ok = " << std::boolalpha << learned.ok() << "\n";
  std::cout << "trained()      = " << model.trained() << "\n";
  std::cout << "feature_count() = " << model.feature_count() << "\n";

  std::cout << "infer_scores = " << model.infer_scores(x).value() << "\n";
  std::cout << "infer        = " << model.infer(x).value() << "\n";
  std::cout << "assess (Accuracy) = " << model.assess(x, y).value() << "\n";

  return 0;
}
```

Output

```text
learn ok = true
trained()      = true
feature_count() = 2
infer_scores = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[10.103888, 20.207777, -10.103888, -20.207777]
infer        = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[1, 1, 0, 0]
assess (Accuracy) = pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[1]
```


### Example 2

The `SparseCsrMatrix` overload — the same data, pre-converted, fit and
scored identically to Example 1's `SparseTripletMatrix` form.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const cls::SparseCsrMatrix csr = cls::sparse_triplet_to_csr(x).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier via_triplet;
  via_triplet.learn(x, y);
  cls::SparseLinearBinaryClassifier via_csr;
  via_csr.learn(csr, y);

  const double diff = (via_triplet.infer_scores(x).value() - via_csr.infer_scores(csr).value())
                           .abs().amax(0, false).item<double>();
  std::cout << "max abs diff between the two forms = " << diff << "\n";

  return 0;
}
```

Output

```text
max abs diff between the two forms = 0
```

### Example 3

`linear_options.objective` set to `LeastSquares` (a regression value) is refused, and so is `Hinge`: this class fits the logistic objective only.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier model;
  cls::LinearFamilyOptions wrong_objective{};
  wrong_objective.objective = cls::LinearObjective::LeastSquares;
  const cls::Status refused = model.learn(x, y, {}, wrong_objective);
  std::cout << "LeastSquares ok = " << std::boolalpha << refused.ok() << "\n";
  std::cout << "message = " << refused.message << "\n";

  cls::LinearFamilyOptions hinge = cls::sparse_logistic_options();
  hinge.objective = cls::LinearObjective::Hinge;
  const cls::Status hinge_status = model.learn(x, y, {}, hinge);
  std::cout << "Hinge ok = " << hinge_status.ok() << "\n";

  return 0;
}
```

Output

```text
LeastSquares ok = false
message = SparseLinearBinaryClassifier supports LinearObjective::Logistic only.
Hinge ok = false
```


### Example 4

`linear_options.fit_intercept = false` fits through the origin, so the scores differ from the default fit; the difference printed here is the largest gap between the two sets of scores.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier with_intercept;
  with_intercept.learn(x, y);

  cls::LinearFamilyOptions no_intercept = cls::sparse_logistic_options();
  no_intercept.fit_intercept = false;
  cls::SparseLinearBinaryClassifier without_intercept;
  without_intercept.learn(x, y, {}, no_intercept);

  const double diff = (with_intercept.infer_scores(x).value() - without_intercept.infer_scores(x).value())
                           .abs().amax(0, false).item<double>();
  std::cout << "max abs diff (fit_intercept = false) = " << diff << "\n";

  return 0;
}
```

Output

```text
max abs diff (fit_intercept = false) = 2.41229e-12
```


### Example 5

`regularization = L2` shrinks the fitted weights toward zero, `None` leaves the penalty out, and `L1` is refused.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::LinearFamilyOptions no_penalty = cls::sparse_logistic_options();
  no_penalty.regularization = cls::RegularizationKind::None;
  cls::SparseLinearBinaryClassifier none;
  none.learn(x, y, {}, no_penalty);

  cls::LinearFamilyOptions l2 = cls::sparse_logistic_options();
  l2.regularization = cls::RegularizationKind::L2;
  l2.regularization_strength = 1.0;
  cls::SparseLinearBinaryClassifier regularized;
  regularized.learn(x, y, {}, l2);

  std::cout << "scores, no penalty = " << none.infer_scores(x).value() << "\n";
  std::cout << "scores, L2 penalty = " << regularized.infer_scores(x).value() << "\n";

  cls::LinearFamilyOptions l1 = cls::sparse_logistic_options();
  l1.regularization = cls::RegularizationKind::L1;
  l1.regularization_strength = 1.0;
  const cls::Status l1_status = regularized.learn(x, y, {}, l1);
  std::cout << "L1 ok = " << std::boolalpha << l1_status.ok() << "\n";

  return 0;
}
```

Output

```text
scores, no penalty = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[13.82279, 27.645584, -13.82279, -27.645575]
scores, L2 penalty = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[0.28726461, 0.57452922, -0.28726461, -0.57452922]
L1 ok = false
```


### Example 6

`y` holding the two values `0.0` and `5.0`: the larger is the positive class and predictions come back as `0` and `5`, not `0` and `1`. A `y` with three distinct values is refused.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      3, 1, {0, 1, 2}, {0, 0, 0}, {1.0, 2.0, 3.0}).value();
  const pluss::Series two_class = pluss::make_series(
      {0.0, 5.0, 5.0}, {3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier model;
  const cls::Status learned = model.learn(x, two_class);
  std::cout << "learn ok = " << std::boolalpha << learned.ok() << "\n";
  // Predictions carry the label values that were learned, here 0 and 5.
  std::cout << "infer = " << model.infer(x).value() << "\n";

  const pluss::Series three_class = pluss::make_series(
      {0.0, 1.0, 5.0}, {3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));
  const cls::Status refused = model.learn(x, three_class);
  std::cout << "three labels ok = " << refused.ok() << "\n";
  std::cout << "message = " << refused.message << "\n";

  return 0;
}
```

Output

```text
learn ok = true
infer = pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[0, 5, 5]
three labels ok = false
message = SparseLinearBinaryClassifier requires exactly two distinct label classes.
```


### Example 7

`infer`'s `positive_threshold` must lie in `[0, 1]`, so `1.5` is rejected. `assess` scores against the same two labels `learn` saw, with the larger label (`5`) as the positive class.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      3, 1, {0, 1, 2}, {0, 0, 0}, {1.0, 2.0, 3.0}).value();
  const pluss::Series y = pluss::make_series(
      {0.0, 5.0, 5.0}, {3}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));
  cls::SparseLinearBinaryClassifier model;
  model.learn(x, y);

  cls::InferOptions bad_threshold{};
  bad_threshold.positive_threshold = 1.5;
  const cls::StatusOr<pluss::Series> rejected = model.infer(x, bad_threshold);
  std::cout << "positive_threshold=1.5 ok = " << std::boolalpha << rejected.ok() << "\n";

  // assess scores against the same two labels that learn() saw: the larger
  // label (5) is the positive class.
  cls::AssessOptions recall_only{};
  recall_only.metrics = {cls::MetricKind::Recall};
  std::cout << "assess Recall = " << model.assess(x, y, recall_only).value() << "\n";

  return 0;
}
```

Output

```text
positive_threshold=1.5 ok = false
assess Recall = pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[1]
```


### Example 8

Four distinct error conditions: `max_iterations <= 0`, `tolerance <= 0`,
a single-class `y` (minimum equals maximum), and an `infer` feature-count
mismatch.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::TrainOptions zero_iters{};
  zero_iters.max_iterations = 0;
  cls::SparseLinearBinaryClassifier a;
  std::cout << "max_iterations=0 ok = " << std::boolalpha << a.learn(x, y, zero_iters).ok() << "\n";

  cls::TrainOptions zero_tol{};
  zero_tol.tolerance = 0.0;
  cls::SparseLinearBinaryClassifier b;
  std::cout << "tolerance=0 ok       = " << b.learn(x, y, zero_tol).ok() << "\n";

  const pluss::Series single_class = pluss::make_series(
      {1.0, 1.0, 1.0, 1.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));
  cls::SparseLinearBinaryClassifier c;
  std::cout << "single-class y ok    = " << c.learn(x, single_class).ok() << "\n";

  cls::SparseLinearBinaryClassifier trained;
  trained.learn(x, y);
  const cls::SparseTripletMatrix wrong_cols = cls::make_sparse_triplet(1, 5, {0}, {4}, {1.0}).value();
  std::cout << "feature-count mismatch ok = " << trained.infer_scores(wrong_cols).ok() << "\n";

  return 0;
}
```

Output

```text
max_iterations=0 ok = false
tolerance=0 ok       = false
single-class y ok    = false
feature-count mismatch ok = false
```

### Example 9

`dump_state` / `load_state` round trip — a freshly-restored classifier
predicts identically to the original.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier original;
  original.learn(x, y);
  const std::vector<pluss::Series> state = original.dump_state().value();

  cls::SparseLinearBinaryClassifier restored;
  const cls::Status loaded = restored.load_state(state);
  std::cout << "load_state ok = " << std::boolalpha << loaded.ok() << "\n";

  const double diff = (original.infer_scores(x).value() - restored.infer_scores(x).value())
                           .abs().amax(0, false).item<double>();
  std::cout << "max abs diff after restore = " << diff << "\n";

  return 0;
}
```

Output

```text
load_state ok = true
max abs diff after restore = 0
```

### Example 10

A regression metric (`Mse`) requested from a classifier is rejected with `Status::invalid_argument`.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));
  cls::SparseLinearBinaryClassifier model;
  model.learn(x, y);

  cls::AssessOptions unsupported{};
  unsupported.metrics = {cls::MetricKind::Mse};
  const cls::StatusOr<pluss::Series> rejected = model.assess(x, y, unsupported);
  std::cout << "ok = " << std::boolalpha << rejected.ok() << "\n";
  std::cout << "status code = " << static_cast<int>(rejected.status().code) << "\n";
  std::cout << "message = \"" << rejected.status().message << "\"\n";

  return 0;
}
```

Output

```text
ok = false
status code = 1
message = "score_metrics: regression metric requested on a classification score/label pair."
```


### Example 11

The loss after each step falls, and the step count is how long the fit ran. The program prints the count, the first and last losses, and the loss at the midpoint of the run.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 2, {0, 1, 2, 3}, {0, 0, 1, 1}, {1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 1.0, 0.0, 0.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearBinaryClassifier model;
  model.learn(x, y);

  const std::vector<double> history = model.loss_history();
  std::cout << "steps = " << history.size() << "\n";
  std::cout << "first loss = " << history.front() << "\n";
  std::cout << "last loss = " << history.back() << "\n";
  std::cout << "midpoint loss = " << history[history.size() / 2] << "\n";
  return 0;
}
```

Output

```text
steps = 12
first loss = 0.175062
last loss = 0.000122549
midpoint loss = 0.000597373
```

## Changelog

- **0.1** — constructor, `trained`/`feature_count`, `learn`/`infer_scores`/
  `infer`/`assess` (`SparseTripletMatrix` and `SparseCsrMatrix` overloads),
  `dump_state`/`load_state`.


## See Also

- [`SparseLinearRegressor`](SparseLinearRegressor.md) /
  [`SparseLinearMultiClassifier`](SparseLinearMultiClassifier.md) — the
  regression and multiclass counterparts.
- [`cross_assess_sparse`](cross_assess_sparse.md) — cross-validated
  scoring built on this class.
- [`SparseTripletMatrix`](SparseTripletMatrix.md) / [`SparseCsrMatrix`](SparseCsrMatrix.md) —
  the two input forms.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

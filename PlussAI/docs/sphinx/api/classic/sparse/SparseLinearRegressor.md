# `pluss::ai::classic::SparseLinearRegressor`

A linear regressor fit directly on a sparse matrix. It solves the same
(optionally ridge-penalized) least-squares problem as the dense linear
regressor, by conjugate gradients on the normal equations using only products
with the sparse matrix, so a sparse fit and a dense fit of the same rows
reach the same coefficients — the regression counterpart to
[`SparseLinearBinaryClassifier`](SparseLinearBinaryClassifier.md), sharing
the same shape (no constructor options, a fresh
[`LinearFamilyOptions`](../families/LinearFamilyOptions.md) per `learn`
call, a `SparseTripletMatrix`/`SparseCsrMatrix` overload pair on every
method) without the binary-label bookkeeping.

## Signature

```cpp
classic::SparseLinearRegressor();

bool classic::SparseLinearRegressor::trained() const noexcept;
std::int64_t classic::SparseLinearRegressor::feature_count() const noexcept;

classic::Status classic::SparseLinearRegressor::learn(
    const classic::SparseTripletMatrix& x,
    const pluss::Series& y,
    const classic::TrainOptions& options = {},
    const classic::LinearFamilyOptions& linear_options = {});
classic::Status classic::SparseLinearRegressor::learn(
    const classic::SparseCsrMatrix& x,
    const pluss::Series& y,
    const classic::TrainOptions& options = {},
    const classic::LinearFamilyOptions& linear_options = {});

classic::StatusOr<pluss::Series> classic::SparseLinearRegressor::infer(
    const classic::SparseTripletMatrix& x) const;
classic::StatusOr<pluss::Series> classic::SparseLinearRegressor::infer(
    const classic::SparseCsrMatrix& x) const;
classic::StatusOr<pluss::Series> classic::SparseLinearRegressor::assess(
    const classic::SparseTripletMatrix& x, const pluss::Series& y, const classic::AssessOptions& options = {}) const;
classic::StatusOr<pluss::Series> classic::SparseLinearRegressor::assess(
    const classic::SparseCsrMatrix& x, const pluss::Series& y, const classic::AssessOptions& options = {}) const;

classic::StatusOr<std::vector<pluss::Series>> classic::SparseLinearRegressor::dump_state() const;
classic::Status classic::SparseLinearRegressor::load_state(
    /* a range of pluss::Series -- pass a std::vector<Series> or braced list */ state);
```

## Construction

`SparseLinearRegressor()` takes no arguments; `LinearFamilyOptions` is
supplied fresh per `learn` call:

- `regularization` / `regularization_strength` — `None` or an L2 penalty
  added to the diagonal of the normal equations for every coefficient
  except the intercept (see [Example 5](#example-5)). `L1` and `Elastic`
  are refused with `Status::not_implemented`.
- `objective` — must be `LeastSquares`. `LinearObjective::RobustLeast` and
  every other value are refused with `Status::not_implemented`, unlike the
  batch `Linear` family and
  [`OnlineLinearRegressor`](../online/OnlineLinearRegressor.md), which
  support the robust objective. See [Example 3](#example-3).
- `fit_intercept` — `false` fits through the origin. See
  [Example 4](#example-4).
- `elastic_l1_ratio` / `robust_transition` — not used.

The default `LinearFamilyOptions` already carries a small L2 penalty
(`1e-6`), so a fit that should have no penalty sets
`regularization = RegularizationKind::None`.

## State

`trained()` — `bool` — `true` once `learn` has succeeded.

`feature_count()` — `std::int64_t` — the column count `learn` (or
`load_state`) established.

## Methods

`learn(x, y, options = {}, linear_options = {})`
: Solves `(XᵀX + λD) w = Xᵀy` — the system the dense least-squares fit
  solves, `λ` the L2 strength and `D` the identity with the intercept's
  entry zero — by conjugate gradients. `options.max_iterations` and
  `options.tolerance` must both be `> 0`. `y` may hold any finite
  values — there is no class-count requirement the way
  [`SparseLinearBinaryClassifier::learn`](SparseLinearBinaryClassifier.md#methods)
  has. Resets all fitted state on every call.

`infer(x)`
: The raw linear prediction (`bias + weights · x`) — no threshold, no
  transform.

`assess(x, y, options = {})`
: The metrics are the ones the dense regressor's `assess` computes, with
  `options.regression_quantile` for `QuantileLoss`. `options.metrics`
  empty (the default) requests `{Mse, Rmse, R2}`. A classification metric
  is rejected. `options.sample_weights` is refused with
  `Status::not_implemented`.

`loss_history()`
: One entry: half the mean squared error of the fit on the training rows, from the single solve. Empty before `learn`.

`dump_state()` / `load_state(state)`
: `[metadata, weights]` — the same shape as
  [`SparseLinearBinaryClassifier`'s own](SparseLinearBinaryClassifier.md#methods).

## Errors

- `learn`: `options.max_iterations <= 0` or `options.tolerance <= 0` —
  `Status::invalid_argument`.
- `learn`: `y` undefined, its length not matching the row count, or
  non-finite — `Status::invalid_argument` / `Status::shape_mismatch`.
- `learn`: the fit diverges — `Status::numerical_failure`.
- `learn`: an `objective` other than `LeastSquares`, `L1` or `Elastic`
  regularization, or an unused `TrainOptions` field —
  `Status::not_implemented`.
- `infer` / `assess`: called before a successful `learn` —
  `Status::precondition`.
- `infer` / `assess`: the matrix's column count does not match
  `feature_count()` — `Status::shape_mismatch`.
- `assess`: `y` undefined, or its length not matching the row count —
  `Status::invalid_argument` / `Status::shape_mismatch`.
- `assess`: a classification metric requested —
  `Status::invalid_argument`; `options.sample_weights` set —
  `Status::not_implemented`.
- `load_state`: fewer than 2 tensors, or a coefficient-vector length
  mismatch — `Status::invalid_argument` / `Status::shape_mismatch`.

## Practical Examples

The full lifecycle, the `SparseCsrMatrix` overload proven identical to
`SparseTripletMatrix`, `objective = RobustLeast` refused, `fit_intercept`
changing the fit, L2 regularization shrinking the fit, an error roundup, a
`dump_state`/`load_state` round trip, and the loss history.

### Example 1

Four rows, one feature, `y` an exact linear function of it.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor model;
  const cls::Status learned = model.learn(x, y);
  std::cout << "learn ok = " << std::boolalpha << learned.ok() << "\n";
  std::cout << "trained()       = " << model.trained() << "\n";
  std::cout << "feature_count() = " << model.feature_count() << "\n";
  std::cout << "infer = " << model.infer(x).value() << "\n";
  std::cout << "assess (default [Mse, Rmse, R2]) = " << model.assess(x, y).value() << "\n";

  return 0;
}
```

Output

```text
learn ok = true
trained()       = true
feature_count() = 1
infer = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[2.0000006, 4.0000002, 5.9999998, 7.9999994]
assess (default [Mse, Rmse, R2]) = pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[1.9999993e-13, 4.4721351e-07, 1]
```


### Example 2

The `SparseCsrMatrix` overload, proven identical to the
`SparseTripletMatrix` form.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const cls::SparseCsrMatrix csr = cls::sparse_triplet_to_csr(x).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor via_triplet;
  via_triplet.learn(x, y);
  cls::SparseLinearRegressor via_csr;
  via_csr.learn(csr, y);

  const double diff = (via_triplet.infer(x).value() - via_csr.infer(csr).value())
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

`objective = RobustLeast` is refused: this class fits plain least squares only.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor model;
  cls::LinearFamilyOptions robust{};
  robust.objective = cls::LinearObjective::RobustLeast;
  robust.robust_transition = 1.0;
  const cls::Status refused = model.learn(x, y, {}, robust);
  std::cout << "RobustLeast ok = " << std::boolalpha << refused.ok() << "\n";
  std::cout << "message = " << refused.message << "\n";

  return 0;
}
```

Output

```text
RobustLeast ok = false
message = SparseLinearRegressor supports LinearObjective::LeastSquares only.
```


### Example 4

`fit_intercept = false` fits through the origin, so the predictions differ from the default fit; the difference printed here is the largest gap between the two sets of predictions.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor with_default;
  with_default.learn(x, y);

  cls::LinearFamilyOptions no_intercept{};
  no_intercept.fit_intercept = false;
  cls::SparseLinearRegressor without_intercept_flag;
  without_intercept_flag.learn(x, y, {}, no_intercept);

  const double diff = (with_default.infer(x).value() - without_intercept_flag.infer(x).value())
                           .abs().amax(0, false).item<double>();
  std::cout << "max abs diff (fit_intercept = false) = " << diff << "\n";

  return 0;
}
```

Output

```text
max abs diff (fit_intercept = false) = 6.66667e-07
```


### Example 5

`regularization = None` recovers the exact line; `L2` shrinks the fit toward zero.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::LinearFamilyOptions no_penalty{};
  no_penalty.regularization = cls::RegularizationKind::None;
  cls::SparseLinearRegressor none;
  none.learn(x, y, {}, no_penalty);

  cls::LinearFamilyOptions l2{};
  l2.regularization = cls::RegularizationKind::L2;
  l2.regularization_strength = 1.0;
  cls::SparseLinearRegressor regularized;
  regularized.learn(x, y, {}, l2);

  std::cout << "infer, no penalty = " << none.infer(x).value() << "\n";
  std::cout << "infer, L2 penalty = " << regularized.infer(x).value() << "\n";

  return 0;
}
```

Output

```text
infer, no penalty = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[2, 4, 6, 8]
infer, L2 penalty = pluss::Series(shape=[4], strides=[1], dtype=float64, platform=cpu, numel=4, contiguous=true)
data=[2.5, 4.1666667, 5.8333333, 7.5]
```


### Example 6

An error roundup: `max_iterations <= 0`, `tolerance <= 0`, and an `infer`
feature-count mismatch.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::TrainOptions zero_iters{};
  zero_iters.max_iterations = 0;
  cls::SparseLinearRegressor a;
  std::cout << "max_iterations=0 ok = " << std::boolalpha << a.learn(x, y, zero_iters).ok() << "\n";

  cls::TrainOptions zero_tol{};
  zero_tol.tolerance = 0.0;
  cls::SparseLinearRegressor b;
  std::cout << "tolerance=0 ok       = " << b.learn(x, y, zero_tol).ok() << "\n";

  cls::SparseLinearRegressor trained;
  trained.learn(x, y);
  const cls::SparseTripletMatrix wrong_cols = cls::make_sparse_triplet(1, 5, {0}, {4}, {1.0}).value();
  std::cout << "feature-count mismatch ok = " << trained.infer(wrong_cols).ok() << "\n";

  return 0;
}
```

Output

```text
max_iterations=0 ok = false
tolerance=0 ok       = false
feature-count mismatch ok = false
```

### Example 7

`dump_state` / `load_state` round trip.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      4, 1, {0, 1, 2, 3}, {0, 0, 0, 0}, {1.0, 2.0, 3.0, 4.0}).value();
  const pluss::Series y = pluss::make_series(
      {2.0, 4.0, 6.0, 8.0}, {4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor original;
  original.learn(x, y);
  const std::vector<pluss::Series> state = original.dump_state().value();

  cls::SparseLinearRegressor restored;
  const cls::Status loaded = restored.load_state(state);
  std::cout << "load_state ok = " << std::boolalpha << loaded.ok() << "\n";

  const double diff = (original.infer(x).value() - restored.infer(x).value())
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

### Example 8

The least-squares fit is one solve, so the history holds one entry: half the mean squared error on the training rows.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;

  const cls::SparseTripletMatrix x = cls::make_sparse_triplet(
      6, 2, {0, 1, 2, 3, 4, 5}, {0, 0, 1, 1, 0, 1}, {1.0, 2.0, 1.0, 2.0, 1.0, 2.0}).value();
  const pluss::Series y = pluss::make_series(
      {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}, {6}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU));

  cls::SparseLinearRegressor model;
  model.learn(x, y);

  const std::vector<double> history = model.loss_history();
  std::cout << "entries = " << history.size() << "\n";
  std::cout << "loss = " << history.front() << "\n";
  return 0;
}
```

Output

```text
entries = 1
loss = 0.933333
```

## Changelog

- **0.1** — constructor, `trained`/`feature_count`, `learn`/`infer`/
  `assess` (`SparseTripletMatrix` and `SparseCsrMatrix` overloads),
  `dump_state`/`load_state`.


## See Also

- [`SparseLinearBinaryClassifier`](SparseLinearBinaryClassifier.md) /
  [`SparseLinearMultiClassifier`](SparseLinearMultiClassifier.md) — the
  classification counterparts.
- [`cross_assess_sparse`](cross_assess_sparse.md) — cross-validated
  scoring built on this class.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

# `pluss::ai::classic::regression_metrics`

Compute Mse/Rmse/Mae/R2/QuantileLoss from truth and prediction vectors you already
hold — the regression counterpart to
[`classification_metrics`](classification_metrics.md), for predictions that
did not come directly from a `RegressorBase::infer` call (for instance,
after inverse-transforming predictions back out of a rescaled label space).

## Signature

```cpp
classic::StatusOr<pluss::Series> classic::regression_metrics(
    const pluss::Series& truth,
    const pluss::Series& prediction,
    const std::vector<classic::MetricKind>& metrics = {},
    double quantile = 0.5);
```

## What It Does

Computes the requested regression `metrics` -- Mse, Rmse, Mae, R2, and/or QuantileLoss --
directly from a truth vector and a prediction vector, with no model or
batch involved. Reach for this when predictions came from somewhere other
than a direct `RegressorBase::infer` call, such as after inverse-
transforming predictions back out of a rescaled label space.

## Parameters

`truth` / `prediction`
: Rank-any `Series` (reshaped to rank-1 internally), equal length, at least
  one sample. Both must be defined.

`metrics`
: Which `MetricKind`s to compute, in order. Empty (the default) requests
  `{Mse, Rmse, R2}` — the same default every regression `assess` in this
  reference uses. Only `Mse`, `Rmse`, `Mae`, `R2`, `QuantileLoss` are
  supported; anything else is rejected.

`quantile`
: The level `QuantileLoss` scores, strictly between 0 and 1 (default `0.5`,
  half the mean absolute error). Raising it charges under-prediction more
  than over-prediction. It changes nothing for the other metrics, but it is
  validated on every call.

## Returns

A `StatusOr<Series>`, `Float64`, length `metrics.size()` (or `3` for the
default list), one value per requested metric in request order:

- `Mse` — mean squared error, `mean((prediction - truth)^2)`.
- `Rmse` — `sqrt(Mse)`.
- `Mae` — mean absolute error, `mean(|prediction - truth|)`.
- `R2` — the coefficient of determination,
  `1 - sum((prediction - truth)^2) / sum((truth - mean(truth))^2)`. When
  `truth`'s own variance is at or below machine epsilon (a constant or
  near-constant truth vector, where R2 is otherwise undefined) it is `1.0` if
  the predictions match the truth to machine epsilon and `0.0` otherwise; this
  fallback is chosen by `truth`'s variance alone, never by `prediction`'s.
- `QuantileLoss` — the pinball loss at `quantile`: the mean of
  `quantile * r` where `r = truth - prediction` is not negative, and
  `(quantile - 1) * r` where it is.

## Errors

- `truth` or `prediction` undefined — `Status::invalid_argument`.
- Length mismatch — `Status::shape_mismatch`.
- Zero-length input — `Status::invalid_argument`.
- A requested `MetricKind` outside `{Mse, Rmse, Mae, R2, QuantileLoss}` —
  `Status::invalid_argument`.
- `quantile` not strictly between 0 and 1 — `Status::invalid_argument`.

## Practical Examples

The default metric list on an exact-fit case (R2 = 1), a reordered explicit
subset, the constant-truth fallback, and `QuantileLoss` at two levels plus the
error for a level outside (0, 1).

### Example 1

Predictions matching truth exactly: `Mse`/`Rmse`/`Mae` all `0`, `R2 = 1`.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const pluss::Series truth = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64);
  const pluss::Series pred = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64);

  const pluss::Series values = cls::regression_metrics(truth, pred).value();
  std::cout << "[Mse, Rmse, R2] = " << values << "\n";

  return 0;
}
```

Output

```text
[Mse, Rmse, R2] = pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[0, 0, 1]
```

### Example 2

An imperfect fit, requesting `Mae` before `Mse`.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const pluss::Series truth = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64);
  const pluss::Series pred = pluss::make_series({1.0, 3.0, 3.0, 6.0}, {4}, f64);

  const pluss::Series values =
      cls::regression_metrics(truth, pred, {cls::MetricKind::Mae, cls::MetricKind::Mse}).value();
  std::cout << "[Mae, Mse] = " << values << "\n";

  return 0;
}
```

Output

```text
[Mae, Mse] = pluss::Series(shape=[2], strides=[1], dtype=float64, platform=cpu, numel=2, contiguous=true)
data=[0.75, 1.25]
```

### Example 3

A constant truth vector: `R2` is `0.0` for an inexact prediction (and `1.0` for
an exact one) instead of dividing by a zero total sum of squares.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const pluss::Series truth = pluss::make_series({5.0, 5.0, 5.0}, {3}, f64);
  const pluss::Series pred = pluss::make_series({4.0, 5.0, 6.0}, {3}, f64);

  const pluss::Series values = cls::regression_metrics(truth, pred, {cls::MetricKind::R2}).value();
  std::cout << "R2 (constant truth) = " << values << "\n";

  return 0;
}
```

Output

```text
R2 (constant truth) = pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[0]
```

### Example 4

`QuantileLoss` at the default level and at `0.8`, then a level outside
(0, 1).

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const pluss::Series truth = pluss::make_series({1.0, 2.0, 3.0, 4.0}, {4}, f64);
  const pluss::Series pred = pluss::make_series({1.0, 3.0, 3.0, 6.0}, {4}, f64);

  const pluss::Series median =
      cls::regression_metrics(truth, pred, {cls::MetricKind::QuantileLoss}).value();
  std::cout << "QuantileLoss at 0.5 = " << median << "\n";

  const pluss::Series high =
      cls::regression_metrics(truth, pred, {cls::MetricKind::QuantileLoss}, 0.8).value();
  std::cout << "QuantileLoss at 0.8 = " << high << "\n";

  const auto bad = cls::regression_metrics(truth, pred, {cls::MetricKind::QuantileLoss}, 1.5);
  std::cout << "quantile 1.5: " << bad.status().message << "\n";

  return 0;
}
```

Output

```text
QuantileLoss at 0.5 = pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[0.375]
QuantileLoss at 0.8 = pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[0.15]
quantile 1.5: regression_metrics: quantile must satisfy 0 < q < 1.
```

## Changelog

- **0.1** — `Mse`/`Rmse`/`Mae`/`R2`.
- **0.2** — `QuantileLoss` and the `quantile` parameter.

## See Also

- [`classification_metrics`](classification_metrics.md) — the
  classification counterpart.
- [`EstimatorBase::assess`](../estimators/EstimatorBase/assess.md) — the
  model-attached path with the same default metric list.

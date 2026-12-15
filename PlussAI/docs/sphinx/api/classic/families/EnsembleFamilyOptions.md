# `pluss::ai::classic::EnsembleFamilyOptions`

`EnsembleFamilyOptions` configures an ensemble of trees: `method` picks the
combination strategy (bagging, random forest, gradient boosting, AdaBoost),
and the remaining four fields tune how many base learners are combined, how
aggressively boosting proceeds and how deep each tree grows.

## Fields

### `method`

`EnsembleMethod method = EnsembleMethod::RandomForest`

The ensemble strategy: `Bagging` (bootstrap-aggregated trees, each on a
resampled subset of rows), `RandomForest` (bagging plus per-split feature
subsampling — the default and the usual first choice), `GradientBoost`
(sequential trees, each fit to the previous ensemble's residual/gradient),
`AdaBoost` (sequential trees, each up-weighting the previous ensemble's
mistakes).

### `learners`

`std::int64_t learners = 100`

The number of base trees in the ensemble. `> 0`. More learners generally
improve `Bagging` / `RandomForest` accuracy with diminishing returns (and no
overfitting risk from the count alone); for `GradientBoost` / `AdaBoost`, too
many learners *can* overfit, especially paired with a high `learning_rate`.

### `subsample`

`double subsample = 1.0`

The row fraction each base learner trains on. `0 < subsample <= 1`. `1.0`
(the default) uses every row for every learner under `RandomForest` /
`GradientBoost`'s own internal resampling; lowering it adds an extra layer of
randomness (stochastic gradient boosting-style) that can reduce overfitting
at the cost of more variance per learner.

### `learning_rate`

`double learning_rate = 0.1`

Only meaningful for the boosting methods (`GradientBoost`, `AdaBoost`) —
shrinks each successive learner's contribution to the ensemble. `> 0`. Smaller
values need more `learners` to reach the same fit but generalize better;
larger values fit faster (fewer learners needed) but overfit more easily.
Ignored by `Bagging` / `RandomForest`, which do not have a sequential
correction step to shrink.

### `max_depth`

`std::int64_t max_depth = pluss::ai::classic::kMethodTreeDepth`

The depth of every tree in the ensemble. `kMethodTreeDepth` (the default)
lets the method choose its usual depth: unlimited for `Bagging` and
`RandomForest`, 3 for `GradientBoost` and for the AdaBoost regressor, and 1
(a one-split stump) for the AdaBoost classifier. `-1` means unlimited and any
value `>= 0` is that depth. Boosting needs shallow trees: every tree is a
small correction to the ones before it, and trees grown until they fit their
residuals exactly stop correcting and start copying the noise. Raise it when
the target depends on interactions of more than three columns; lower it to 1
for an additive model.

## Guidance

Start with `RandomForest` and its defaults — it is the most forgiving method
to mis-tune. Move to `GradientBoost` when you need the extra accuracy boosting
often provides and are willing to tune `learners` and `learning_rate`
together (they trade off directly: halving `learning_rate` roughly doubles
the `learners` needed for a comparable fit).

## Practical Example 1

`learners` and `method` together — a random forest's accuracy improving with
more trees, on a pattern a single tree under-fits.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const cls::Series x = pluss::make_series(
      {0.0, 0.0, 1.0, 1.0, 0.1, 0.1, 0.9, 0.9,
       0.0, 1.0, 0.0, 1.0, 0.1, 0.9, 0.1, 0.9},
      {16}, f64).reshape({8, 2});
  const cls::Series y = pluss::make_series({0, 1, 1, 0, 0, 1, 1, 0}, {8}, f64);
  cls::LabeledBatch batch{};
  batch.features.x = x;
  batch.y = y;

  auto fit_and_score = [&](std::int64_t learners) {
    cls::EnsembleFamilyOptions opts{};
    opts.method = cls::EnsembleMethod::RandomForest;
    opts.learners = learners;
    cls::StatusOr<std::unique_ptr<cls::ClassifierBase>> made = cls::make_classifier(
        cls::ModelSpec{cls::TaskKind::Classification, cls::ModelFamily::Ensemble, opts});
    made.value()->learn(batch);
    cls::AssessOptions assess{};
    assess.metrics = {cls::MetricKind::Accuracy};
    return made.value()->assess(batch, assess).value().item<double>();
  };

  std::cout << "learners = 1   train accuracy: " << fit_and_score(1) << "\n";
  std::cout << "learners = 100 train accuracy: " << fit_and_score(100) << "\n";

  return 0;
}
```

Output

```text
learners = 1   train accuracy: 0.625
learners = 100 train accuracy: 0.75
```

## Practical Example 2

`max_depth` on a gradient-boosted regressor: stumps, depth 3, unlimited and
the default, which equals depth 3 for this method.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

// max_depth sets how deep every tree of a boosted ensemble grows; the default of three keeps each tree a rough correction.
int main() {
  namespace cls = pluss::ai::classic;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const cls::Series x = pluss::make_series(
      {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0}, {12, 1}, f64);
  const cls::Series y = pluss::make_series(
      {0.0, 1.5, 1.0, 3.5, 3.0, 5.5, 5.0, 7.5, 7.0, 9.5, 9.0, 11.5}, {12}, f64);
  cls::LabeledBatch batch{};
  batch.features.x = x;
  batch.y = y;

  auto train_mse = [&](std::int64_t depth) {
    cls::EnsembleFamilyOptions opts{};
    opts.method = cls::EnsembleMethod::GradientBoost;
    opts.learners = 5;
    opts.max_depth = depth;
    auto made = cls::make_regressor(cls::ModelSpec{cls::TaskKind::Regression, cls::ModelFamily::Ensemble, opts});
    made.value()->learn(batch);
    cls::AssessOptions assess{};
    assess.metrics = {cls::MetricKind::Mse};
    return made.value()->assess(batch, assess).value().items<double>().front();
  };

  std::cout << "max_depth = 1 (stumps)       train MSE: " << train_mse(1) << "\n";
  std::cout << "max_depth = 3                train MSE: " << train_mse(3) << "\n";
  std::cout << "max_depth = -1 (unlimited)   train MSE: " << train_mse(-1) << "\n";
  std::cout << "default (method's own depth) train MSE: " << train_mse(cls::kMethodTreeDepth) << "\n";
  return 0;
}
```

Output

```text
max_depth = 1 (stumps)       train MSE: 6.02284
max_depth = 3                train MSE: 4.30329
max_depth = -1 (unlimited)   train MSE: 4.27615
default (method's own depth) train MSE: 4.30329
```

## Changelog

- **0.1** — `method`, `learners`, `subsample`, `learning_rate`.
- **0.0.7** — `max_depth`. Gradient boosting trees are depth 3 and the AdaBoost classifier uses stumps by default; earlier they were grown without a limit.

## See Also

- [`TreeFamilyOptions`](TreeFamilyOptions.md) — the single-tree base this
  ensembles.
- [`ModelSpec`](ModelSpec.md) — carries this as one `FamilyOptions`
  alternative.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

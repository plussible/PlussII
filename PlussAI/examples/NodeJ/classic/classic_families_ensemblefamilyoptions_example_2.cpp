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

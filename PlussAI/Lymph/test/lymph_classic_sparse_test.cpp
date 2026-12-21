// Sparse linear models against the dense linear models of classic on the same matrix.
//
// A sparse matrix with implicit zeros and the dense matrix that has those zeros written out describe the same
// problem, so the sparse and dense fits must reach the same coefficients, scores, labels and metrics. Covered: binary,
// multiclass and regression; the intercept switch; the L2 strength; labels that are not 0 and 1 and keep their type;
// every assess metric against the dense assess; state round trips; and the options the sparse solvers do not use are
// refused instead of being ignored.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
namespace sparse = pluss::ai::lymph::models::sparse;
using pluss::ScalarType;
using pluss::Series;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

static const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);

static std::vector<double> flat(const Series& s) {
  return s.to(pluss::pCPU, ScalarType::Float64).reshape({-1}).contiguous().items<double>();
}

static double max_gap(const std::vector<double>& a, const std::vector<double>& b) {
  if (a.size() != b.size()) return 1e300;
  double gap = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) gap = std::max(gap, std::fabs(a[i] - b[i]));
  return gap;
}

struct Problem {
  sparse::Triplet triplet;
  Series dense;       // [n, p], the same matrix with its zeros written out
  std::int64_t n = 0, p = 0;
};

static Problem make_problem(std::int64_t n, std::int64_t p, std::int64_t seed, double keep_above) {
  const std::vector<double> x = flat(pluss::series::randn({n, p}, ScalarType::Float64, seed).to(pluss::pCPU, ScalarType::Float64));
  std::vector<std::int64_t> rows, cols;
  std::vector<double> values, dense(x.size(), 0.0);
  for (std::int64_t i = 0; i < n; ++i)
    for (std::int64_t j = 0; j < p; ++j) {
      const double v = x[static_cast<std::size_t>(i * p + j)];
      if (std::fabs(v) > keep_above) {
        rows.push_back(i);
        cols.push_back(j);
        values.push_back(v);
        dense[static_cast<std::size_t>(i * p + j)] = v;
      }
    }
  Problem out{sparse::make_triplet(n, p, rows, cols, values), pluss::make_series(dense, {n, p}, f64), n, p};
  return out;
}

static Series with_noise_labels(const Problem& pr, int classes, std::int64_t seed) {
  const auto d = flat(pr.dense);
  const auto noise = flat(pluss::series::randn({pr.n}, ScalarType::Float64, seed).to(pluss::pCPU, ScalarType::Float64));
  std::vector<double> y(static_cast<std::size_t>(pr.n));
  for (std::int64_t i = 0; i < pr.n; ++i) {
    const double s = d[static_cast<std::size_t>(i * pr.p)] + 0.5 * d[static_cast<std::size_t>(i * pr.p + 1)] + 0.4 * noise[static_cast<std::size_t>(i)];
    y[static_cast<std::size_t>(i)] = classes == 2 ? (s > 0.1 ? 1.0 : 0.0) : (s > 0.6 ? 2.0 : (s > -0.6 ? 1.0 : 0.0));
  }
  return pluss::make_series(y, {pr.n}, f64);
}

static void binary_equals_dense() {
  const Problem pr = make_problem(300, 5, 3, 0.4);
  const Series y = with_noise_labels(pr, 2, 8);
  for (const bool intercept : {true, false})
    for (const double l2 : {0.0, 1e-6, 0.05, 1.0}) {
      const std::string tag = std::string(intercept ? "intercept" : "no intercept") + ", l2 " + std::to_string(l2) + ": ";
      lymph::LinearFamilyOptions opts{};
      opts.objective = cls::LinearObjective::Logistic;
      opts.regularization = l2 > 0.0 ? cls::RegularizationKind::L2 : cls::RegularizationKind::None;
      opts.regularization_strength = l2;
      opts.fit_intercept = intercept;
      sparse::BinaryLinearModel sp{};
      sp.learn_(pr.triplet, y, {}, opts);
      auto est = cls::make_classifier(lymph::models::logistic_regression(opts).model_spec().value()).move_value();
      check(est->learn(cls::LabeledBatch{{pr.dense}, y}).ok(), tag + "dense fits");
      const auto dense_scores = flat(est->infer_scores(cls::FeatureBatch{pr.dense}).value());
      check(max_gap(flat(sp.infer_scores(pr.triplet)), dense_scores) < 1e-7, tag + "scores equal the dense scores (gap " + std::to_string(max_gap(flat(sp.infer_scores(pr.triplet)), dense_scores)) + ")");
      check(flat(sp.infer(pr.triplet)) == flat(est->infer(cls::FeatureBatch{pr.dense}).value()), tag + "labels equal the dense labels");
      const std::vector<lymph::MetricKind> metrics = {
          lymph::MetricKind::Accuracy, lymph::MetricKind::BalancedAccuracy, lymph::MetricKind::Precision, lymph::MetricKind::Recall,
          lymph::MetricKind::F1, lymph::MetricKind::Specificity, lymph::MetricKind::LogLoss, lymph::MetricKind::Brier,
          lymph::MetricKind::RocAuc, lymph::MetricKind::Mcc, lymph::MetricKind::CohenKappa, lymph::MetricKind::AveragePrecision,
          lymph::MetricKind::Gini, lymph::MetricKind::GeometricMean};
      const auto got = flat(sp.assess_series(pr.triplet, y, {.metrics = metrics}));
      const auto want = flat(est->assess(cls::LabeledBatch{{pr.dense}, y}, {.metrics = metrics}).value());
      check(max_gap(got, want) < 1e-7, tag + "every binary metric equals the dense assess (gap " + std::to_string(max_gap(got, want)) + ")");
    }
}

static void labels_keep_values_and_type() {
  const Problem pr = make_problem(120, 3, 5, 0.3);
  const Series y01 = with_noise_labels(pr, 2, 9);
  std::vector<double> v = flat(y01);
  for (double& e : v) e = e > 0.5 ? 7.0 : -3.0;
  const Series y = pluss::make_series(v, {pr.n}, f64).to(pluss::pCPU, ScalarType::Int64);
  sparse::BinaryLinearModel sp{};
  sp.learn_(pr.triplet, y);
  const Series pred = sp.infer(pr.triplet);
  check(pred.scalar_type() == ScalarType::Int64, "predictions keep the label type");
  auto est = cls::make_classifier(lymph::models::logistic_regression().model_spec().value()).move_value();
  check(est->learn(cls::LabeledBatch{{pr.dense}, y}).ok(), "dense fits integer labels");
  const Series dense_pred = est->infer(cls::FeatureBatch{pr.dense}).value();
  check(dense_pred.scalar_type() == pred.scalar_type(), "the label type is the dense one");
  check(flat(pred) == flat(dense_pred), "predictions are the original label values (-3 and 7), as dense");
  // The saved state restores labels and type.
  sparse::BinaryLinearModel copy{};
  copy.load_state_(pluss::msharp::RangeView::Series(sp.dump_state()));
  check(copy.infer(pr.triplet).scalar_type() == ScalarType::Int64 && flat(copy.infer(pr.triplet)) == flat(pred), "a loaded state predicts the same labels");
  // Assessing on other classes is refused as in dense.
  try {
    (void)sp.assess_series(pr.triplet, y01);
    check(false, "other class values are refused by assess");
  } catch (const pluss::Error&) {
  }
  // Exactly two classes are required.
  try {
    sparse::BinaryLinearModel bad{};
    bad.learn_(pr.triplet, pluss::series::zeros({pr.n}, f64));
    check(false, "one class is refused");
  } catch (const pluss::Error&) {
  }
}

static void multiclass_equals_dense() {
  const Problem pr = make_problem(400, 5, 6, 0.4);
  const Series y = with_noise_labels(pr, 3, 12);
  lymph::LinearFamilyOptions opts{};
  opts.objective = cls::LinearObjective::Logistic;
  opts.regularization_strength = 1e-3;
  sparse::MultiLinearModel sp{};
  sp.learn_(pr.triplet, y, {}, opts);
  auto est = cls::make_classifier(lymph::models::logistic_regression(opts).model_spec().value()).move_value();
  check(est->learn(cls::LabeledBatch{{pr.dense}, y}).ok(), "dense multiclass fits");
  const auto gap = max_gap(flat(sp.infer_scores(pr.triplet)), flat(est->infer_scores(cls::FeatureBatch{pr.dense}).value()));
  check(gap < 1e-7, "multiclass scores equal the dense scores (gap " + std::to_string(gap) + ")");
  check(flat(sp.infer(pr.triplet)) == flat(est->infer(cls::FeatureBatch{pr.dense}).value()), "multiclass labels equal the dense labels");
  const std::vector<lymph::MetricKind> metrics = {
      lymph::MetricKind::Accuracy, lymph::MetricKind::BalancedAccuracy, lymph::MetricKind::Precision, lymph::MetricKind::Recall,
      lymph::MetricKind::F1, lymph::MetricKind::LogLoss, lymph::MetricKind::Brier, lymph::MetricKind::RocAuc,
      lymph::MetricKind::Mcc, lymph::MetricKind::CohenKappa};
  const auto got = flat(sp.assess_series(pr.triplet, y, {.metrics = metrics}));
  const auto want = flat(est->assess(cls::LabeledBatch{{pr.dense}, y}, {.metrics = metrics}).value());
  check(max_gap(got, want) < 1e-7, "every multiclass metric equals the dense assess (gap " + std::to_string(max_gap(got, want)) + ")");
  sparse::MultiLinearModel copy{};
  copy.load_state_(pluss::msharp::RangeView::Series(sp.dump_state()));
  check(flat(copy.infer(pr.triplet)) == flat(sp.infer(pr.triplet)), "a loaded multiclass state predicts the same labels");
}

static void regression_equals_dense() {
  const Problem pr = make_problem(300, 5, 4, 0.4);
  const auto d = flat(pr.dense);
  const auto noise = flat(pluss::series::randn({pr.n}, ScalarType::Float64, 21).to(pluss::pCPU, ScalarType::Float64));
  std::vector<double> yv(static_cast<std::size_t>(pr.n));
  for (std::int64_t i = 0; i < pr.n; ++i)
    yv[static_cast<std::size_t>(i)] = 2.0 + 1.5 * d[static_cast<std::size_t>(i * pr.p)] - 0.7 * d[static_cast<std::size_t>(i * pr.p + 2)] + 0.1 * noise[static_cast<std::size_t>(i)];
  const Series y = pluss::make_series(yv, {pr.n}, f64);
  for (const bool intercept : {true, false})
    for (const double l2 : {0.0, 0.5}) {
      const std::string tag = std::string(intercept ? "intercept" : "no intercept") + ", l2 " + std::to_string(l2) + ": ";
      lymph::LinearFamilyOptions opts{};
      opts.regularization = l2 > 0.0 ? cls::RegularizationKind::L2 : cls::RegularizationKind::None;
      opts.regularization_strength = l2;
      opts.fit_intercept = intercept;
      sparse::LinearRegressorModel sp{};
      sp.learn_(pr.triplet, y, {}, opts);
      auto est = cls::make_regressor(lymph::models::linear_regression(opts).model_spec().value()).move_value();
      check(est->learn(cls::LabeledBatch{{pr.dense}, y}).ok(), tag + "dense fits");
      const auto gap = max_gap(flat(sp.infer(pr.triplet)), flat(est->infer(cls::FeatureBatch{pr.dense}).value()));
      check(gap < 1e-7, tag + "predictions equal the dense predictions (gap " + std::to_string(gap) + ")");
      const std::vector<lymph::MetricKind> metrics = {lymph::MetricKind::Mse, lymph::MetricKind::Rmse, lymph::MetricKind::Mae,
                                                      lymph::MetricKind::R2, lymph::MetricKind::QuantileLoss};
      const auto got = flat(sp.assess_series(pr.triplet, y, {.metrics = metrics, .regression_quantile = 0.8}));
      const auto want = flat(est->assess(cls::LabeledBatch{{pr.dense}, y}, {.metrics = metrics, .regression_quantile = 0.8}).value());
      check(max_gap(got, want) < 1e-7, tag + "every regression metric equals the dense assess (gap " + std::to_string(max_gap(got, want)) + ")");
    }
}

static void unused_options_are_refused() {
  const Problem pr = make_problem(60, 3, 2, 0.3);
  const Series y = with_noise_labels(pr, 2, 3);
  auto refused = [&](const std::string& what, auto&& fit) {
    try {
      fit();
      check(false, what + " is refused");
    } catch (const pluss::Error&) {
    }
  };
  lymph::LinearFamilyOptions l1{};
  l1.objective = cls::LinearObjective::Logistic;
  l1.regularization = cls::RegularizationKind::L1;
  refused("L1", [&] { sparse::BinaryLinearModel m{}; m.learn_(pr.triplet, y, {}, l1); });
  lymph::LinearFamilyOptions hinge{};
  hinge.objective = cls::LinearObjective::Hinge;
  refused("the hinge objective", [&] { sparse::BinaryLinearModel m{}; m.learn_(pr.triplet, y, {}, hinge); });
  refused("a regression objective on a classifier", [&] { sparse::BinaryLinearModel m{}; m.learn_(pr.triplet, y, {}, lymph::LinearFamilyOptions{}); });
  lymph::TrainOptions weighted{};
  weighted.sample_weights = pluss::series::ones({pr.n}, f64);
  refused("sample weights", [&] { sparse::BinaryLinearModel m{}; m.learn_(pr.triplet, y, weighted); });
  lymph::TrainOptions balanced{};
  balanced.class_weight = cls::ClassWeightMode::Balanced;
  refused("class weights", [&] { sparse::BinaryLinearModel m{}; m.learn_(pr.triplet, y, balanced); });
  refused("a classification objective on the regressor", [&] {
    lymph::LinearFamilyOptions o{};
    o.objective = cls::LinearObjective::Logistic;
    sparse::LinearRegressorModel m{};
    m.learn_(pr.triplet, y, {}, o);
  });
}

static void cross_validation_matches_by_hand() {
  const Problem pr = make_problem(240, 4, 14, 0.4);
  const Series y = with_noise_labels(pr, 2, 15);
  cls::SplitOptions split{};
  split.plan = cls::CVPlanKind::CrossVal;
  split.folds = 4;
  split.random.seed = 3;
  const auto report = sparse::cross_assess_binary(pr.triplet, y, split, {}, {.metrics = {lymph::MetricKind::Accuracy, lymph::MetricKind::LogLoss}});
  check(report.folds.size() == 4, "four folds");
  lymph::LinearFamilyOptions opts = ::pluss::ai::nodej::sparse_logistic_options();
  for (std::size_t f = 0; f < report.folds.size(); ++f) {
    const auto train = cls::slice_labeled_batch(cls::LabeledBatch{{pr.dense}, y}, report.folds[f].train_indices).move_value();
    const auto test = cls::slice_labeled_batch(cls::LabeledBatch{{pr.dense}, y}, report.folds[f].test_indices).move_value();
    auto est = cls::make_classifier(lymph::models::logistic_regression(opts).model_spec().value()).move_value();
    check(est->learn(train).ok(), "dense fold fits");
    const auto want = flat(est->assess(test, {.metrics = {lymph::MetricKind::Accuracy, lymph::MetricKind::LogLoss}}).value());
    const auto got = flat(report.folds[f].metrics);
    check(max_gap(got, want) < 1e-7, "fold " + std::to_string(f) + " metrics equal the dense fold (gap " + std::to_string(max_gap(got, want)) + ")");
  }
}

int main() {
  binary_equals_dense();
  labels_keep_values_and_type();
  multiclass_equals_dense();
  regression_equals_dense();
  unused_options_are_refused();
  std::cout << (failures == 0 ? "lymph sparse: all checks passed" : "lymph sparse: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

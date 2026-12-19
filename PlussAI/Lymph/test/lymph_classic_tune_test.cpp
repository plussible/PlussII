// selection::tune_specs against a by-hand run: every trial's objective is classic fitted on each fold's training rows
// and scored on its test rows; the best spec is the first trial with the best objective, in the direction the metric
// asks for.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
namespace sel = pluss::ai::lymph::selection;
using pluss::ScalarType;
using pluss::Series;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

static std::vector<double> flat(const Series& s) {
  return s.to(pluss::pCPU, ScalarType::Float64).reshape({-1}).contiguous().items<double>();
}

int main() {
  lymph::LabeledBatch batch{};
  batch.features.x = pluss::series::randn({120, 3}, ScalarType::Float64, 19).to(pluss::pCPU, ScalarType::Float64);
  const Series s = batch.features.x.select(1, 0) + 0.5 * batch.features.x.select(1, 1);
  batch.y = (s > 0.1).to(ScalarType::Float64);

  const std::vector<lymph::ModelSpec> specs = {lymph::models::logistic_regression().model_spec().value(),
                                               lymph::models::decision_tree_classifier({.max_depth = 2}).model_spec().value(),
                                               lymph::models::decision_tree_classifier({.max_depth = 6}).model_spec().value(),
                                               lymph::models::knn_classifier().model_spec().value()};
  lymph::SplitOptions split{};
  split.plan = lymph::CVPlanKind::CrossVal;
  split.folds = 4;
  split.random.seed = 11;

  for (const lymph::MetricKind metric : {lymph::MetricKind::Accuracy, lymph::MetricKind::LogLoss}) {
    const auto result = sel::tune_specs(specs, batch, split, {}, {}, metric);
    check(result.report.trials.size() == specs.size(), "one trial per spec");
    std::int64_t best = -1;
    double best_value = 0;
    const bool minimize = metric == lymph::MetricKind::LogLoss;
    for (std::size_t c = 0; c < specs.size(); ++c) {
      double total = 0;
      for (const auto& fold : result.report.trials[c].assess.folds) {
        const auto train = cls::slice_labeled_batch(batch, fold.train_indices).move_value();
        const auto test = cls::slice_labeled_batch(batch, fold.test_indices).move_value();
        auto est = cls::make_classifier(specs[c]).move_value();
        check(est->learn(train).ok(), "classic fits the fold");
        const Series metrics = est->assess(test, {.metrics = {metric}}).value();
        total += flat(metrics)[0];
      }
      const double want = total / static_cast<double>(result.report.trials[c].assess.folds.size());
      const double got = result.report.trials[c].objective;
      const std::string tag = std::string(minimize ? "log loss" : "accuracy") + ", spec " + std::to_string(c);
      check(std::fabs(got - want) < 1e-12, tag + ": objective equals classic by hand (" + std::to_string(got) + " vs " + std::to_string(want) + ")");
      if (best < 0 || (minimize ? want < best_value : want > best_value)) {
        best = static_cast<std::int64_t>(c);
        best_value = want;
      }
    }
    check(result.report.best_index == best, std::string(minimize ? "log loss" : "accuracy") + ": the best trial is the first with the best objective in the metric's direction");
    check(result.best_spec.family == specs[static_cast<std::size_t>(best)].family, "best_spec is the best trial's spec");
  }
  std::cout << (failures == 0 ? "lymph classic tune: all checks passed" : "lymph classic tune: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

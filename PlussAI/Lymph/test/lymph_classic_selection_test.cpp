// lymph model selection against a direct classic call: compare() with per-candidate options, custom scorers and
// refits, grid and random search, and the grid itself. Every trial's fold metrics are recomputed by hand from the fold
// indices lymph reports, by fitting classic on the training rows and scoring the test rows.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <set>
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

static lymph::LabeledBatch make_batch(std::int64_t n, bool regression, std::uint64_t seed) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::series::randn({n, 3}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  const Series s = b.features.x.select(1, 0) + b.features.x.select(1, 1) * 0.5;
  b.y = regression ? s + 0.1 * b.features.x.select(1, 2) : (s > 0.2).to(ScalarType::Float64);
  return b;
}

// Accuracy of a hand-fitted classic classifier on one fold.
static double classic_accuracy(const lymph::ModelSpec& spec, const lymph::LabeledBatch& batch, const lymph::FoldAssessResult& fold,
                               const lymph::TrainOptions& opts = {}) {
  const auto train = cls::slice_labeled_batch(batch, fold.train_indices).move_value();
  const auto test = cls::slice_labeled_batch(batch, fold.test_indices).move_value();
  auto est = cls::make_classifier(spec).move_value();
  cls::TrainOptions t{};
  t.random = opts.random;
  if (!est->learn(train, t).ok()) return std::nan("");
  const std::vector<double> predicted = flat(est->infer(cls::FeatureBatch{test.features.x}).value());
  const std::vector<double> truth = flat(test.y);
  double right = 0;
  for (std::size_t i = 0; i < truth.size(); ++i) right += predicted[i] == truth[i] ? 1.0 : 0.0;
  return right / static_cast<double>(truth.size());
}

static void compare_matches_classic() {
  const lymph::LabeledBatch batch = make_batch(120, false, 21);
  namespace m = lymph::models;
  std::vector<sel::Candidate> candidates;
  candidates.emplace_back("logistic", m::logistic_regression());
  candidates.emplace_back("tree", m::decision_tree_classifier());
  candidates.emplace_back("knn", m::knn_classifier());
  candidates.emplace_back("bayes", m::gaussian_nb_classifier());

  sel::CrossValOptions cv{};
  cv.folds = 4;
  cv.random_state = 5;
  const auto result = sel::compare(candidates, batch, cv, {}, {.metrics = {lymph::MetricKind::Accuracy}});

  check(result.report.trials.size() == 4, "one trial per candidate");
  double best = -1;
  std::int64_t best_index = -1;
  for (std::size_t c = 0; c < candidates.size(); ++c) {
    const auto& trial = result.report.trials[c];
    check(trial.name == candidates[c].name, "trial " + std::to_string(c) + " keeps its candidate's name");
    double total = 0;
    for (const auto& fold : trial.cv.report.folds) {
      const double want = classic_accuracy(candidates[c].model.model_spec().value(), batch, fold);
      check(flat(fold.metrics)[0] == want, trial.name + ": fold accuracy equals classic exactly");
      total += want;
    }
    const double mean = total / static_cast<double>(trial.cv.report.folds.size());
    check(std::fabs(trial.objective - mean) < 1e-12, trial.name + ": objective is the mean over folds");
    if (trial.objective > best) {
      best = trial.objective;
      best_index = static_cast<std::int64_t>(c);
    }
    // Every candidate is scored on the same folds.
    check(flat(trial.cv.report.folds[0].test_indices) == flat(result.report.trials[0].cv.report.folds[0].test_indices),
          trial.name + ": same folds as the first candidate");
  }
  check(result.report.best_index == best_index, "best_index is the first candidate with the highest objective");
  check(result.report.best_name == candidates[static_cast<std::size_t>(best_index)].name, "best_name follows best_index");
  check(result.report.ranked_indices.front() == best_index, "the ranking starts with the best candidate");
  for (std::size_t i = 1; i < result.report.ranked_indices.size(); ++i) {
    check(result.report.trials[static_cast<std::size_t>(result.report.ranked_indices[i - 1])].objective >=
              result.report.trials[static_cast<std::size_t>(result.report.ranked_indices[i])].objective,
          "the ranking is in falling objective order");
  }
  check(result.report.board().ncases() == 4, "board has one row per trial");

  // Refit: the best model is classic fitted on every row.
  const auto refit = sel::compare(candidates, batch, cv, {}, {.metrics = {lymph::MetricKind::Accuracy}}, lymph::MetricKind::Accuracy,
                                  lymph::TuneObjectivePolicy::Auto, {.fit_top = 2, .fit_bottom = 1});
  check(refit.report.best_index == best_index, "refitting does not change the winner");
  auto est = cls::make_classifier(candidates[static_cast<std::size_t>(best_index)].model.model_spec().value()).move_value();
  check(est->learn(cls::LabeledBatch{{batch.features.x}, batch.y}).ok(), "classic fits every row");
  check(flat(refit.best().infer(batch.features)) == flat(est->infer(cls::FeatureBatch{batch.features.x}).value()),
        "the refit best model predicts as classic fitted on every row does");
  check(refit.fitted.size() == 2 && refit.bottom_fitted.size() == 1, "fit_top and fit_bottom count the refits");
  const auto last = static_cast<std::size_t>(refit.report.ranked_indices.back());
  auto worst = cls::make_classifier(candidates[last].model.model_spec().value()).move_value();
  check(worst->learn(cls::LabeledBatch{{batch.features.x}, batch.y}).ok(), "classic fits the worst candidate");
  check(flat(refit.worst().infer(batch.features)) == flat(worst->infer(cls::FeatureBatch{batch.features.x}).value()),
        "the refit worst model is the last-ranked candidate");

  // A custom scorer: the objective is its own mean over the folds, and its direction is its own.
  const auto scored = sel::compare(
      candidates, batch, cv, {}, {},
      sel::make_scorer("error_rate",
                       [](const Series& truth, const Series& prediction) {
                         const auto t = flat(truth);
                         const auto p = flat(prediction);
                         double wrong = 0;
                         for (std::size_t i = 0; i < t.size(); ++i) wrong += t[i] != p[i] ? 1.0 : 0.0;
                         return wrong / static_cast<double>(t.size());
                       },
                       /*greater_is_better=*/false));
  for (std::size_t c = 0; c < candidates.size(); ++c) {
    check(std::fabs(scored.report.trials[c].objective - (1.0 - result.report.trials[c].objective)) < 1e-12,
          "a custom error-rate scorer is one minus the accuracy, candidate " + std::to_string(c));
  }
  check(scored.report.best_index == best_index, "the lowest error rate is the highest accuracy");
  check(scored.report.objective_minimize, "a custom scorer says which way is better");

  // A candidate's own TrainOptions apply to it and to no other.
  {
    std::vector<sel::Candidate> two;
    two.emplace_back("forest seed 1", m::random_forest_classifier({.learners = 6}));
    lymph::TrainOptions other{};
    other.random.seed = 99;
    two.emplace_back("forest seed 99", m::random_forest_classifier({.learners = 6}), other);
    lymph::TrainOptions shared{};
    shared.random.seed = 1;
    const auto r = sel::compare(two, batch, cv, shared, {.metrics = {lymph::MetricKind::Accuracy}});
    for (std::size_t c = 0; c < 2; ++c) {
      double total = 0;
      for (const auto& fold : r.report.trials[c].cv.report.folds) {
        total += classic_accuracy(two[c].model.model_spec().value(), batch, fold, c == 0 ? shared : other);
      }
      check(std::fabs(r.report.trials[c].objective - total / 4.0) < 1e-12,
            "candidate " + std::to_string(c) + " trains with its own seed");
    }
  }

  // A mix of tasks is refused.
  try {
    std::vector<sel::Candidate> mixed;
    mixed.emplace_back("c", m::logistic_regression());
    mixed.emplace_back("r", m::linear_regression());
    (void)sel::compare(mixed, batch, cv);
    check(false, "mixed tasks are refused");
  } catch (const pluss::Error&) {
  }
  try {
    (void)sel::compare({}, batch, cv);
    check(false, "no candidates is refused");
  } catch (const pluss::Error&) {
  }
}

// A scorer that returns NaN for some candidates: the winner is the best finite one.
static void nan_objective() {
  const lymph::LabeledBatch batch = make_batch(60, false, 3);
  namespace m = lymph::models;
  std::vector<sel::Candidate> candidates;
  candidates.emplace_back("first (NaN)", m::logistic_regression());
  candidates.emplace_back("second", m::decision_tree_classifier());
  candidates.emplace_back("third", m::gaussian_nb_classifier());
  int call = 0;
  sel::CrossValOptions cv{};
  cv.folds = 3;
  cv.max_parallel = 1;
  // Scores candidate 0's three folds, then the others, in order: NaN for the first three calls.
  const auto r = sel::compare(candidates, batch, cv, {}, {},
                              sel::make_scorer("odd", [&](const Series&, const Series&) {
                                ++call;
                                return call <= 3 ? std::nan("") : static_cast<double>(call);
                              }));
  check(std::isnan(r.report.trials[0].objective), "the NaN candidate keeps its NaN objective");
  check(r.report.best_index != 0, "a NaN objective cannot be the best candidate");
  check(!r.report.ranked_indices.empty() && r.report.ranked_indices.front() == r.report.best_index, "the ranking starts at best_index");
}

static void search_matches_classic() {
  const lymph::LabeledBatch batch = make_batch(100, false, 8);
  const std::vector<sel::GridAxis> axes = {{.name = "depth", .values = {1.0, 2.0, 4.0}}, {.name = "leaf", .values = {1.0, 5.0}}};

  // The grid: the last axis changes fastest, and every combination appears once.
  check(sel::grid_size(axes) == 6, "grid_size is the product of the axis sizes");
  const auto points = sel::grid_points(axes);
  const std::vector<std::pair<double, double>> want = {{1, 1}, {1, 5}, {2, 1}, {2, 5}, {4, 1}, {4, 5}};
  bool order = points.size() == want.size();
  for (std::size_t i = 0; order && i < want.size(); ++i) {
    order = points[i].at("depth") == want[i].first && points[i].at("leaf") == want[i].second;
    const auto at = sel::grid_point_at(static_cast<std::int64_t>(i), axes);
    order = order && at.at("depth") == points[i].at("depth") && at.at("leaf") == points[i].at("leaf");
  }
  check(order, "grid points run with the last axis fastest, as itertools.product and ParameterGrid do");

  const std::function<lymph::models::Model(const sel::GridPoint&)> make = [](const sel::GridPoint& p) {
    return lymph::models::decision_tree_classifier({.max_depth = static_cast<std::int64_t>(p.at("depth")),
                                                    .min_samples_leaf = static_cast<std::int64_t>(p.at("leaf"))});
  };
  sel::CrossValOptions cv{};
  cv.folds = 3;
  cv.random_state = 4;
  const auto result = sel::grid(axes, cv).run(make, batch, {}, {.metrics = {lymph::MetricKind::Accuracy}});
  check(result.report.trials.size() == 6, "grid search runs every point");
  double best = -1;
  std::int64_t best_index = -1;
  for (std::size_t i = 0; i < 6; ++i) {
    const auto& trial = result.report.trials[i];
    check(trial.name == points[i].label(), "trial " + std::to_string(i) + " is named after its point");
    double total = 0;
    for (const auto& fold : trial.cv.report.folds) total += classic_accuracy(make(points[i]).model_spec().value(), batch, fold);
    check(std::fabs(trial.objective - total / 3.0) < 1e-12, trial.name + ": objective equals classic by hand");
    if (trial.objective > best) {
      best = trial.objective;
      best_index = static_cast<std::int64_t>(i);
    }
  }
  check(result.report.best_index == best_index, "grid search picks the first best point");
  check(flat(result.best().infer(batch.features)) ==
            [&] {
              auto est = cls::make_classifier(make(points[static_cast<std::size_t>(best_index)]).model_spec().value()).move_value();
              (void)est->learn(cls::LabeledBatch{{batch.features.x}, batch.y});
              return flat(est->infer(cls::FeatureBatch{batch.features.x}).value());
            }(),
        "the best model is classic's fit of the best point on every row");

  // Random search draws distinct grid points, the same ones for the same seed.
  auto draw = [&](std::uint64_t seed) {
    sel::CrossValOptions c = cv;
    c.random_state = seed;
    const auto r = sel::random(axes, 4, c).run(make, batch, {}, {.metrics = {lymph::MetricKind::Accuracy}});
    std::vector<std::string> names;
    for (const auto& t : r.report.trials) names.push_back(t.name);
    return names;
  };
  const auto a = draw(7);
  check(a.size() == 4 && std::set<std::string>(a.begin(), a.end()).size() == 4, "random search draws distinct points");
  check(a == draw(7), "the same seed draws the same points");
  bool inside = true;
  for (const auto& name : a) {
    inside = inside && std::any_of(points.begin(), points.end(), [&](const sel::GridPoint& p) { return p.label() == name; });
  }
  check(inside, "every drawn point is a point of the grid");
  try {
    (void)sel::grid({{.name = "empty", .values = {}}}, cv).run(make, batch);
    check(false, "an empty axis is refused");
  } catch (const pluss::Error&) {
  }
}

int main() {
  compare_matches_classic();
  nan_objective();
  search_matches_classic();
  std::cout << (failures == 0 ? "lymph classic selection: all checks passed" : "lymph classic selection: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

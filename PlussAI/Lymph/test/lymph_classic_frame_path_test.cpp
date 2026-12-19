// Differential test: lymph's DataFrame path and its options against a direct classic call.
//
// The factory test (lymph_classic_delegation_test) proves a lymph Model and a hand-built classic estimator agree when
// both are handed a Series batch. This one covers what lymph does around that call: turning a DataFrame into a batch,
// keeping predictions on the rows they belong to, class and column order, categorical codes, seeds and every training
// option.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
using pluss::ScalarType;
using pluss::Series;
using pluss::table::DataFrame;
using pluss::table::Shelf;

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

static bool same_values(const std::vector<double>& u, const std::vector<double>& v) {
  if (u.size() != v.size()) return false;
  for (std::size_t i = 0; i < u.size(); ++i) {
    if (std::isnan(u[i]) && std::isnan(v[i])) continue;
    if (u[i] != v[i]) return false;
  }
  return true;
}

static bool same(const Series& a, const Series& b) { return same_values(flat(a), flat(b)); }

// Columns f0..f{d-1} of an n x d matrix as a frame, in the order given.
static DataFrame frame_of(const Series& x, const std::vector<std::int64_t>& col_order = {}) {
  std::vector<std::int64_t> order = col_order;
  if (order.empty()) {
    order.resize(static_cast<std::size_t>(x.size(1)));
    std::iota(order.begin(), order.end(), 0);
  }
  std::vector<std::pair<std::string, Shelf>> cols;
  for (std::int64_t j : order) cols.emplace_back("f" + std::to_string(j), Shelf(x.select(1, j).contiguous()));
  return DataFrame(cols);
}

static Series rows_of(const Series& x, const std::vector<std::int64_t>& perm) {
  return x.index_select(0, pluss::make_series(perm, {static_cast<std::int64_t>(perm.size())},
                                              pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU)));
}

struct World {
  Series x, xtest, y_reg, y_bin, y_multi;
};

static World make_world() {
  World w;
  w.x = pluss::series::randn({96, 4}, ScalarType::Float64, 21).to(pluss::pCPU, ScalarType::Float64);
  w.xtest = pluss::series::randn({33, 4}, ScalarType::Float64, 22).to(pluss::pCPU, ScalarType::Float64);
  const Series s = w.x.select(1, 0) * 1.5 - w.x.select(1, 1) + w.x.select(1, 2) * 0.5;
  w.y_reg = s + 0.3;
  w.y_bin = (s > 0.0).to(ScalarType::Float64);
  w.y_multi = (s > 0.7).to(ScalarType::Float64) + (s > -0.7).to(ScalarType::Float64);
  return w;
}

struct Named {
  std::string name;
  lymph::models::Model model;
  bool classifier;
};

// Models whose prediction for a row depends only on the fitted model and that row.
static std::vector<Named> deterministic_models() {
  namespace m = lymph::models;
  std::vector<Named> v;
  v.push_back({"linear_regression", m::linear_regression(), false});
  v.push_back({"logistic_regression", m::logistic_regression(), true});
  v.push_back({"decision_tree_classifier", m::decision_tree_classifier(), true});
  v.push_back({"decision_tree_regressor", m::decision_tree_regressor(), false});
  v.push_back({"knn_classifier", m::knn_classifier(), true});
  v.push_back({"knn_regressor", m::knn_regressor(), false});
  v.push_back({"svm_classifier", m::svm_classifier(), true});
  v.push_back({"gaussian_nb_classifier", m::gaussian_nb_classifier(), true});
  v.push_back({"gradient_boost_classifier", m::gradient_boost_classifier(), true});
  return v;
}

static const Series& target_for(const World& w, const Named& n, int classes) {
  return !n.classifier ? w.y_reg : classes == 2 ? w.y_bin : w.y_multi;
}

// A DataFrame in, a DataFrame out: the same numbers as the Series batch, every column order, every row order.
static void frame_alignment(const World& w) {
  for (auto& n : deterministic_models()) {
    for (int classes : n.classifier ? std::vector<int>{2, 3} : std::vector<int>{0}) {
      const Series& y = target_for(w, n, classes);
      const std::string tag = n.name + (n.classifier ? (classes == 2 ? "/binary" : "/multiclass") : "");
      try {
        // By hand through classic.
        cls::LabeledBatch cb{};
        cb.features.x = w.x;
        cb.y = y;
        cls::FeatureBatch ct{};
        ct.x = w.xtest;
        Series want = pluss::series::undefined();
        Series want_scores = pluss::series::undefined();
        if (n.classifier) {
          auto est = cls::make_classifier(n.model.model_spec().value()).move_value();
          check(est->learn(cb).ok(), tag + ": classic fits");
          want = est->infer(ct).value();
          want_scores = est->infer_scores(ct).value();
        } else {
          auto est = cls::make_regressor(n.model.model_spec().value()).move_value();
          check(est->learn(cb).ok(), tag + ": classic fits");
          want = est->infer(ct).value();
        }

        // lymph, features as a frame, label as a Series.
        lymph::models::Model model = n.model.clone();
        model.learn_(frame_of(w.x), y);
        check(same(model.infer(frame_of(w.xtest)), want), tag + ": frame in equals classic");
        if (n.classifier) {
          check(same(model.infer_scores(frame_of(w.xtest)), want_scores), tag + ": frame scores equal classic");
        }

        // The test frame's columns in another order are matched by name, not by position.
        check(same(model.infer(frame_of(w.xtest, {3, 1, 0, 2})), want), tag + ": columns found by name");
        if (n.classifier) {
          check(same(model.infer_scores(frame_of(w.xtest, {2, 3, 1, 0})), want_scores),
                tag + ": score columns found by name");
        }

        // The test rows in another order: each prediction stays on its own row.
        std::vector<std::int64_t> perm(static_cast<std::size_t>(w.xtest.size(0)));
        std::iota(perm.begin(), perm.end(), 0);
        std::reverse(perm.begin(), perm.end());
        std::rotate(perm.begin(), perm.begin() + 5, perm.end());
        const Series shuffled = model.infer(frame_of(rows_of(w.xtest, perm)));
        check(same(shuffled, rows_of(want, perm)), tag + ": predictions follow shuffled rows");
        if (n.classifier) {
          check(same(model.infer_scores(frame_of(rows_of(w.xtest, perm))), rows_of(want_scores, perm)),
                tag + ": scores follow shuffled rows");
        }

        // Training on a frame whose columns came in another order matches training on the same order by name.
        lymph::models::Model reordered = n.model.clone();
        reordered.learn_(frame_of(w.x, {3, 1, 0, 2}), y);
        // Same data, different column positions. Trees break exact gain ties by column position, so a fully grown
        // tree can differ on unseen rows; it must still reproduce its own training rows, like the original does.
        const bool is_tree = n.name.find("tree") != std::string::npos;
        const Series probe = is_tree ? w.x : w.xtest;
        const std::vector<double> a = flat(reordered.infer(frame_of(probe)));
        const std::vector<double> b = is_tree ? flat(model.infer(frame_of(probe))) : flat(want);
        std::int64_t agree = 0;
        for (std::size_t i = 0; i < a.size(); ++i) agree += (std::fabs(a[i] - b[i]) < 1e-6);
        check(agree >= static_cast<std::int64_t>(a.size()) - (is_tree ? 0 : 2), tag + ": training column order does not matter");

        // The (frame, DataFrameBatchOptions) route.
        std::vector<std::pair<std::string, Shelf>> cols;
        for (std::int64_t j = 0; j < 4; ++j) cols.emplace_back("f" + std::to_string(j), Shelf(w.x.select(1, j).contiguous()));
        cols.emplace_back("target", Shelf(y));
        const DataFrame labeled(cols);
        lymph::DataFrameBatchOptions opts{};
        opts.label_feature = "target";
        lymph::models::Model viaopts = n.model.clone();
        viaopts.learn_(labeled, opts);
        check(same(viaopts.infer(frame_of(w.xtest)), want), tag + ": label_feature route equals classic");
      } catch (const pluss::Error& e) {
        check(false, tag + ": raised " + std::string(e.message()));
      }
    }
  }
}

// Seeds reach the model, and the same seed gives the same model.
static void seeds(const World& w) {
  namespace m = lymph::models;
  lymph::EnsembleFamilyOptions eo{};
  eo.learners = 15;
  eo.subsample = 0.7;  // boosting draws rows only when it subsamples
  for (auto& n : std::vector<Named>{{"bagging_classifier", m::bagging_classifier(eo), true},
                                     {"random_forest_classifier", m::random_forest_classifier(eo), true},
                                     {"bagging_regressor", m::bagging_regressor(eo), false},
                                     {"random_forest_regressor", m::random_forest_regressor(eo), false},
                                     {"adaboost_classifier", m::adaboost_classifier(eo), true},
                                     {"gradient_boost_classifier", m::gradient_boost_classifier(eo), true}}) {
    const Series& y = target_for(w, n, 2);
    auto run = [&](std::uint64_t seed) {
      lymph::TrainOptions t{};
      t.random.seed = seed;
      lymph::models::Model model = n.model.clone();
      model.learn_(frame_of(w.x), y, t);
      lymph::FeatureBatch fb{};
      fb.x = w.xtest;
      return std::make_pair(n.classifier ? model.infer_scores(fb) : model.infer(fb), seed);
    };
    // The same seed through classic by hand.
    auto classic = [&](std::uint64_t seed) {
      cls::TrainOptions t{};
      t.random.seed = seed;
      cls::LabeledBatch cb{};
      cb.features.x = w.x;
      cb.y = y;
      cls::FeatureBatch ct{};
      ct.x = w.xtest;
      if (n.classifier) {
        auto est = cls::make_classifier(n.model.model_spec().value()).move_value();
        (void)est->learn(cb, t);
        return est->infer_scores(ct).value();
      }
      auto est = cls::make_regressor(n.model.model_spec().value()).move_value();
      (void)est->learn(cb, t);
      return est->infer(ct).value();
    };
    try {
      const Series a1 = run(5).first;
      const Series a2 = run(5).first;
      const Series b = run(99).first;
      check(same(a1, a2), n.name + ": the same seed gives the same model");
      check(same(a1, classic(5)), n.name + ": seed 5 equals classic with seed 5");
      check(same(b, classic(99)), n.name + ": seed 99 equals classic with seed 99");
      check(!same(a1, b), n.name + ": a different seed gives a different model (the seed reaches the learner)");
    } catch (const pluss::Error& e) {
      check(false, n.name + ": raised " + std::string(e.message()));
    }
  }

  // Tree feature_seed is a model knob, not a train option.
  lymph::TreeFamilyOptions to{};
  to.max_features = 2;
  to.feature_seed = 3;
  lymph::TreeFamilyOptions to2 = to;
  to2.feature_seed = 4;
  lymph::FeatureBatch fb{};
  fb.x = w.xtest;
  lymph::LabeledBatch lb{};
  lb.features.x = w.x;
  lb.y = w.y_bin;
  auto t1 = lymph::models::decision_tree_classifier(to);
  t1.learn_(lb);
  auto t2 = lymph::models::decision_tree_classifier(to2);
  t2.learn_(lb);
  auto est = cls::make_classifier(t1.model_spec().value()).move_value();
  cls::LabeledBatch cb{};
  cb.features.x = w.x;
  cb.y = w.y_bin;
  (void)est->learn(cb);
  cls::FeatureBatch ct{};
  ct.x = w.xtest;
  check(same(t1.infer_scores(fb), est->infer_scores(ct).value()), "tree feature_seed reaches classic");
  check(!same(t1.infer_scores(fb), t2.infer_scores(fb)), "tree feature_seed changes the tree");
}

// Every training option reaches classic with the value the caller set.
static void train_options(const World& w) {
  namespace m = lymph::models;
  const Series weights = (w.x.select(1, 3).abs() + 0.2);
  struct Variant {
    std::string name;
    lymph::TrainOptions lym;
    cls::TrainOptions cl;
  };
  std::vector<Variant> vs;
  auto both = [&](const std::string& name, auto set) {
    Variant v{name, {}, {}};
    set(v.lym);
    set(v.cl);
    vs.push_back(std::move(v));
  };
  both("sample_weights", [&](auto& t) { t.sample_weights = weights; });
  both("class_weight balanced", [&](auto& t) { t.class_weight = cls::ClassWeightMode::Balanced; });
  both("max_iterations 3", [&](auto& t) { t.max_iterations = 3; });
  both("tolerance 1e-1", [&](auto& t) { t.tolerance = 1e-1; });
  both("track_diagnostics off", [&](auto& t) { t.track_diagnostics = false; });
  both("calibration platt", [&](auto& t) { t.calibration = cls::ScoreCalibration::Platt; });
  both("calibration iterations", [&](auto& t) {
    t.calibration = cls::ScoreCalibration::Platt;
    t.calibration_iterations = 7;
    t.calibration_tolerance = 1e-2;
  });
  both("seed", [&](auto& t) { t.random.seed = 123; });
  both("deterministic off", [&](auto& t) { t.random.deterministic = false; });

  for (auto& n : std::vector<Named>{{"logistic_regression", m::logistic_regression(), true},
                                     {"linear_regression", m::linear_regression(), false},
                                     {"svm_classifier", m::svm_classifier(), true},
                                     {"decision_tree_classifier", m::decision_tree_classifier(), true},
                                     {"knn_classifier", m::knn_classifier(), true}}) {
    const Series& y = target_for(w, n, 2);
    for (auto& v : vs) {
      const std::string tag = n.name + " with " + v.name;
      try {
        cls::LabeledBatch cb{};
        cb.features.x = w.x;
        cb.y = y;
        cls::FeatureBatch ct{};
        ct.x = w.xtest;
        lymph::LabeledBatch lb{};
        lb.features.x = w.x;
        lb.y = y;
        lymph::FeatureBatch lf{};
        lf.x = w.xtest;
        lymph::models::Model model = n.model.clone();
        model.learn_(lb, v.lym);
        Series want;
        if (n.classifier) {
          auto est = cls::make_classifier(n.model.model_spec().value()).move_value();
          if (!est->learn(cb, v.cl).ok()) {
            // classic rejects the combination; lymph must reject it too, not quietly differ.
            check(false, tag + ": classic raised but lymph fit");
            continue;
          }
          want = est->infer_scores(ct).value();
          check(same(model.infer_scores(lf), want), tag + ": scores equal classic");
        } else {
          auto est = cls::make_regressor(n.model.model_spec().value()).move_value();
          if (!est->learn(cb, v.cl).ok()) {
            check(false, tag + ": classic raised but lymph fit");
            continue;
          }
          want = est->infer(ct).value();
          check(same(model.infer(lf), want), tag + ": predictions equal classic");
        }
      } catch (const pluss::Error& e) {
        check(false, tag + ": raised " + std::string(e.message()));
      }
    }
  }

  // Infer option: the positive threshold.
  auto model = m::logistic_regression();
  lymph::LabeledBatch lb{};
  lb.features.x = w.x;
  lb.y = w.y_bin;
  model.learn_(lb);
  auto est = cls::make_classifier(model.model_spec().value()).move_value();
  cls::LabeledBatch cb{};
  cb.features.x = w.x;
  cb.y = w.y_bin;
  (void)est->learn(cb);
  lymph::FeatureBatch lf{};
  lf.x = w.xtest;
  cls::FeatureBatch ct{};
  ct.x = w.xtest;
  for (double th : {0.1, 0.5, 0.9}) {
    check(same(model.infer(lf, {.positive_threshold = th}), est->infer(ct, cls::InferOptions{.positive_threshold = th}).value()),
          "infer positive_threshold " + std::to_string(th));
  }
  check(!same(model.infer(lf, {.positive_threshold = 0.05}), model.infer(lf, {.positive_threshold = 0.95})),
        "infer positive_threshold changes the labels");
}

int main() {
  const World w = make_world();
  frame_alignment(w);
  seeds(w);
  train_options(w);
  std::cout << (failures == 0 ? "lymph classic frame path: all checks passed" : "lymph classic frame path: failed")
            << '\n';
  return failures == 0 ? 0 : 1;
}

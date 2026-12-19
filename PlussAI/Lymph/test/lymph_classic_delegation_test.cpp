// Differential test: every lymph model factory against a direct classic call.
//
// For each factory the same data is fitted twice, once through a lymph Model and once by building the classic
// estimator from the factory's own ModelSpec and calling it by hand, and the two must agree bit for bit (predictions,
// scores, mapped matrices). A second block checks the factories themselves against the spec each name promises, so a
// factory that sets the wrong knob fails here even though both sides would agree on the wrong spec.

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

// Exact agreement, NaN equal to NaN.
static bool same(const Series& a, const Series& b) {
  if (!a.defined() || !b.defined()) return a.defined() == b.defined();
  if (a.numel() != b.numel()) return false;
  const auto u = flat(a);
  const auto v = flat(b);
  for (std::size_t i = 0; i < u.size(); ++i) {
    if (std::isnan(u[i]) && std::isnan(v[i])) continue;
    if (u[i] != v[i]) return false;
  }
  return true;
}

struct Data {
  Series x;       // n x 4, can be negative
  Series xpos;    // n x 4, non-negative (count-like) for the multinomial and complement models
  Series xbin;    // n x 4, zeros and ones for the Bernoulli model
  Series yreg;
  Series ybin;
  Series ymulti;
  Series xtest, xtestpos, xtestbin;
};

static Series matrix(std::int64_t n, std::int64_t d, std::uint64_t seed) {
  return pluss::series::randn({n, d}, ScalarType::Float64, static_cast<std::int64_t>(seed))
      .to(pluss::pCPU, ScalarType::Float64);
}

static Data make_data() {
  Data d;
  const std::int64_t n = 90;
  d.x = matrix(n, 4, 11);
  d.xtest = matrix(30, 4, 12);
  d.xpos = (d.x * 2.0).abs().floor();
  d.xtestpos = (d.xtest * 2.0).abs().floor();
  d.xbin = (d.x > 0.0).to(ScalarType::Float64);
  d.xtestbin = (d.xtest > 0.0).to(ScalarType::Float64);
  const Series score = d.x.select(1, 0) * 1.5 - d.x.select(1, 1) + d.x.select(1, 2) * 0.5;
  d.yreg = score + 0.3;
  d.ybin = (score > 0.0).to(ScalarType::Float64);
  d.ymulti = (score > 0.7).to(ScalarType::Float64) + (score > -0.7).to(ScalarType::Float64);
  return d;
}

// One supervised factory under test.
struct Case {
  std::string name;
  lymph::models::Model model;
  lymph::TaskKind task;
  int features;  // 0 signed, 1 non-negative counts, 2 binary
};

static std::vector<Case> supervised_cases() {
  namespace m = lymph::models;
  using T = lymph::TaskKind;
  std::vector<Case> c;
  auto add = [&](std::string n, m::Model model, T t, int f = 0) { c.push_back({std::move(n), std::move(model), t, f}); };

  add("linear_regression", m::linear_regression(), T::Regression);
  add("logistic_regression", m::logistic_regression(), T::Classification);
  add("hinge_classifier", m::hinge_classifier(), T::Classification);
  add("decision_tree_regressor", m::decision_tree_regressor(), T::Regression);
  add("decision_tree_classifier", m::decision_tree_classifier(), T::Classification);
  lymph::EnsembleFamilyOptions small{};
  small.learners = 12;
  add("bagging_regressor", m::bagging_regressor(small), T::Regression);
  add("random_forest_regressor", m::random_forest_regressor(small), T::Regression);
  add("bagging_classifier", m::bagging_classifier(small), T::Classification);
  add("random_forest_classifier", m::random_forest_classifier(small), T::Classification);
  add("adaboost_classifier", m::adaboost_classifier(small), T::Classification);
  add("knn_regressor", m::knn_regressor(), T::Regression);
  add("knn_classifier", m::knn_classifier(), T::Classification);
  lymph::NeighborFamilyOptions wide{};
  wide.radius = 2.5;
  add("radius_neighbors_regressor", m::radius_neighbors_regressor(wide), T::Regression);
  add("radius_neighbors_classifier", m::radius_neighbors_classifier(wide), T::Classification);
  add("svm_regressor", m::svm_regressor(), T::Regression);
  add("svm_classifier", m::svm_classifier(), T::Classification);
  add("nu_svm_regressor", m::nu_svm_regressor(), T::Regression);
  add("nu_svm_classifier", m::nu_svm_classifier(), T::Classification);
  add("linear_kernel_regressor", m::linear_kernel_regressor(), T::Regression);
  add("rbf_kernel_regressor", m::rbf_kernel_regressor(), T::Regression);
  add("polynomial_kernel_regressor", m::polynomial_kernel_regressor(), T::Regression);
  add("sigmoid_kernel_regressor", m::sigmoid_kernel_regressor(), T::Regression);
  add("linear_kernel_classifier", m::linear_kernel_classifier(), T::Classification);
  add("rbf_kernel_classifier", m::rbf_kernel_classifier(), T::Classification);
  add("polynomial_kernel_classifier", m::polynomial_kernel_classifier(), T::Classification);
  add("sigmoid_kernel_classifier", m::sigmoid_kernel_classifier(), T::Classification);
  add("gaussian_nb_classifier", m::gaussian_nb_classifier(), T::Classification);
  add("gaussian_nb_regressor", m::gaussian_nb_regressor(), T::Regression);
  add("bernoulli_nb_classifier", m::bernoulli_nb_classifier(), T::Classification, 2);
  add("bernoulli_nb_regressor", m::bernoulli_nb_regressor(), T::Regression, 2);
  add("multinomial_nb_classifier", m::multinomial_nb_classifier(), T::Classification, 1);
  add("complement_nb_classifier", m::complement_nb_classifier(), T::Classification, 1);
  add("multinomial_nb_regressor", m::multinomial_nb_regressor(), T::Regression, 1);
  return c;
}

// lymph against the classic estimator built by hand from the same spec.
static void supervised_differential(const Data& d) {
  for (auto& c : supervised_cases()) {
    const Series& xtr = c.features == 0 ? d.x : c.features == 1 ? d.xpos : d.xbin;
    const Series& xte = c.features == 0 ? d.xtest : c.features == 1 ? d.xtestpos : d.xtestbin;
    const bool clf = c.task == lymph::TaskKind::Classification;
    for (int classes : clf ? std::vector<int>{2, 3} : std::vector<int>{0}) {
      // Discrete-likelihood regressors only accept labels their likelihood can model.
      const Series reg = c.features == 2 ? d.yreg.sigmoid() : c.features == 1 ? d.yreg.abs() : d.yreg;
      const Series& y = clf ? (classes == 2 ? d.ybin : d.ymulti) : reg;
      const std::string tag = c.name + (clf ? (classes == 2 ? "/binary" : "/multiclass") : "");
      try {
        lymph::LabeledBatch train{};
        train.features.x = xtr;
        train.y = y;
        lymph::FeatureBatch test{};
        test.x = xte;

        lymph::models::Model model = c.model.clone();
        model.learn_(train);
        const Series got = model.infer(test);

        const cls::ModelSpec spec = c.model.model_spec().value();
        cls::LabeledBatch ctrain{};
        ctrain.features.x = xtr;
        ctrain.y = y;
        cls::FeatureBatch ctest{};
        ctest.x = xte;
        Series want = pluss::series::undefined();
        Series want_scores = pluss::series::undefined();
        if (clf) {
          auto est = cls::make_classifier(spec);
          check(est.ok(), tag + ": classic builds the estimator");
          if (!est.ok()) continue;
          check(est.value()->learn(ctrain).ok(), tag + ": classic fits");
          want = est.value()->infer(ctest).value();
          want_scores = est.value()->infer_scores(ctest).value();
          check(same(model.infer_scores(test), want_scores), tag + ": infer_scores equal classic exactly");
        } else {
          auto est = cls::make_regressor(spec);
          check(est.ok(), tag + ": classic builds the estimator");
          if (!est.ok()) continue;
          check(est.value()->learn(ctrain).ok(), tag + ": classic fits");
          want = est.value()->infer(ctest).value();
        }
        check(same(got, want), tag + ": predictions equal classic exactly");

        // The model reports its own class order and the rows come back in the order they went in.
        check(got.numel() == xte.size(0), tag + ": one prediction per row");
      } catch (const pluss::Error& e) {
        check(false, tag + ": raised " + std::string(e.message()));
      }
    }
  }
}

// Transformers: map() against the classic transformer's map().
static void transformer_differential(const Data& d) {
  namespace m = lymph::models;
  struct T {
    std::string name;
    m::Model model;
  };
  lymph::ClusterFamilyOptions km{};
  km.clusters = 3;
  lymph::DecomposeFamilyOptions pc{};
  pc.components = 2;
  std::vector<T> ts;
  ts.push_back({"kmeans", m::kmeans(km)});
  ts.push_back({"pca", m::pca(pc)});
  ts.push_back({"pca_default", m::pca()});
  ts.push_back({"one_class_svm", m::one_class_svm()});
  ts.push_back({"isolation_detector", m::isolation_detector()});
  for (auto& t : ts) {
    try {
      lymph::FeatureBatch train{};
      train.x = d.x;
      lymph::FeatureBatch test{};
      test.x = d.xtest;
      lymph::models::Model model = t.model.clone();
      const Series mapped = model.learn_map(train);
      const Series mapped_test = model.map(test);

      auto est = cls::make_transformer(t.model.model_spec().value());
      check(est.ok(), t.name + ": classic builds the transformer");
      if (!est.ok()) continue;
      cls::FeatureBatch ctrain{};
      ctrain.x = d.x;
      cls::FeatureBatch ctest{};
      ctest.x = d.xtest;
      const Series want = est.value()->learn_map(ctrain).value();
      check(same(mapped, want), t.name + ": learn_map equals classic exactly");
      check(same(mapped_test, est.value()->map(ctest).value()), t.name + ": map equals classic exactly");
    } catch (const pluss::Error& e) {
      check(false, t.name + ": raised " + std::string(e.message()));
    }
  }
}

// What each factory name promises, written out by hand.
static void factory_specs() {
  namespace m = lymph::models;
  using lymph::ModelFamily;
  using lymph::TaskKind;
  auto spec = [](const m::Model& model) { return model.model_spec().value(); };

  auto lin = [&](const m::Model& model, TaskKind t, lymph::LinearObjective o, const std::string& n) {
    const auto s = spec(model);
    const auto* o2 = std::get_if<lymph::LinearFamilyOptions>(&s.options);
    check(s.task == t && s.family == ModelFamily::Linear && o2 && o2->objective == o, n);
  };
  lin(m::linear_regression(), TaskKind::Regression, lymph::LinearObjective::LeastSquares, "linear_regression spec");
  lin(m::logistic_regression(), TaskKind::Classification, lymph::LinearObjective::Logistic, "logistic_regression spec");
  lin(m::hinge_classifier(), TaskKind::Classification, lymph::LinearObjective::Hinge, "hinge_classifier spec");
  // A caller's own objective choice on the generic factory survives where it makes sense.
  lymph::LinearFamilyOptions robust{};
  robust.objective = lymph::LinearObjective::RobustLeast;
  lin(m::linear_regression(robust), TaskKind::Regression, lymph::LinearObjective::LeastSquares,
      "linear_regression fixes its own objective");

  auto tree = [&](const m::Model& model, TaskKind t, lymph::TreeCriterion c, const std::string& n) {
    const auto s = spec(model);
    const auto* o = std::get_if<lymph::TreeFamilyOptions>(&s.options);
    check(s.task == t && s.family == ModelFamily::Tree && o && o->criterion == c, n);
  };
  tree(m::decision_tree_regressor(), TaskKind::Regression, lymph::TreeCriterion::Mse, "tree regressor default criterion");
  tree(m::decision_tree_classifier(), TaskKind::Classification, lymph::TreeCriterion::Gini,
       "tree classifier default criterion");
  lymph::TreeFamilyOptions entropy{};
  entropy.criterion = lymph::TreeCriterion::Entropy;
  tree(m::decision_tree_classifier(entropy), TaskKind::Classification, lymph::TreeCriterion::Entropy,
       "tree classifier keeps Entropy");
  lymph::TreeFamilyOptions mae{};
  mae.criterion = lymph::TreeCriterion::Mae;
  tree(m::decision_tree_regressor(mae), TaskKind::Regression, lymph::TreeCriterion::Mae, "tree regressor keeps Mae");

  auto ens = [&](const m::Model& model, TaskKind t, lymph::EnsembleMethod me, const std::string& n) {
    const auto s = spec(model);
    const auto* o = std::get_if<lymph::EnsembleFamilyOptions>(&s.options);
    check(s.task == t && s.family == ModelFamily::Ensemble && o && o->method == me, n);
  };
  ens(m::bagging_regressor(), TaskKind::Regression, lymph::EnsembleMethod::Bagging, "bagging_regressor spec");
  ens(m::random_forest_regressor(), TaskKind::Regression, lymph::EnsembleMethod::RandomForest, "rf regressor spec");
  ens(m::bagging_classifier(), TaskKind::Classification, lymph::EnsembleMethod::Bagging, "bagging_classifier spec");
  ens(m::random_forest_classifier(), TaskKind::Classification, lymph::EnsembleMethod::RandomForest, "rf classifier spec");
  ens(m::gradient_boost_regressor(), TaskKind::Regression, lymph::EnsembleMethod::GradientBoost, "gb regressor spec");
  ens(m::gradient_boost_classifier(), TaskKind::Classification, lymph::EnsembleMethod::GradientBoost, "gb classifier spec");
  ens(m::adaboost_classifier(), TaskKind::Classification, lymph::EnsembleMethod::AdaBoost, "adaboost spec");

  auto nb = [&](const m::Model& model, TaskKind t, lymph::NeighborQueryMode q, const std::string& n) {
    const auto s = spec(model);
    const auto* o = std::get_if<lymph::NeighborFamilyOptions>(&s.options);
    check(s.task == t && s.family == ModelFamily::Neighbor && o && o->query_mode == q, n);
  };
  nb(m::knn_regressor(), TaskKind::Regression, lymph::NeighborQueryMode::KNearest, "knn_regressor spec");
  nb(m::knn_classifier(), TaskKind::Classification, lymph::NeighborQueryMode::KNearest, "knn_classifier spec");
  nb(m::radius_neighbors_regressor(), TaskKind::Regression, lymph::NeighborQueryMode::Radius, "radius regressor spec");
  nb(m::radius_neighbors_classifier(), TaskKind::Classification, lymph::NeighborQueryMode::Radius, "radius classifier spec");

  auto ker = [&](const m::Model& model, TaskKind t, lymph::KernelKind k, lymph::KernelForm f, const std::string& n) {
    const auto s = spec(model);
    const auto* o = std::get_if<lymph::KernelFamilyOptions>(&s.options);
    check(s.task == t && s.family == ModelFamily::Kernel && o && o->kernel == k && o->form == f, n);
  };
  using K = lymph::KernelKind;
  using F = lymph::KernelForm;
  ker(m::svm_regressor(), TaskKind::Regression, K::Rbf, F::C, "svm_regressor spec");
  ker(m::svm_classifier(), TaskKind::Classification, K::Rbf, F::C, "svm_classifier spec");
  ker(m::nu_svm_regressor(), TaskKind::Regression, K::Rbf, F::Nu, "nu_svm_regressor spec");
  ker(m::nu_svm_classifier(), TaskKind::Classification, K::Rbf, F::Nu, "nu_svm_classifier spec");
  ker(m::one_class_svm(), TaskKind::Transform, K::Rbf, F::OneClass, "one_class_svm spec");
  ker(m::linear_kernel_regressor(), TaskKind::Regression, K::Linear, F::C, "linear kernel regressor spec");
  ker(m::rbf_kernel_regressor(), TaskKind::Regression, K::Rbf, F::C, "rbf kernel regressor spec");
  ker(m::polynomial_kernel_regressor(), TaskKind::Regression, K::Polynomial, F::C, "poly kernel regressor spec");
  ker(m::sigmoid_kernel_regressor(), TaskKind::Regression, K::Sigmoid, F::C, "sigmoid kernel regressor spec");
  ker(m::linear_kernel_classifier(), TaskKind::Classification, K::Linear, F::C, "linear kernel classifier spec");
  ker(m::rbf_kernel_classifier(), TaskKind::Classification, K::Rbf, F::C, "rbf kernel classifier spec");
  ker(m::polynomial_kernel_classifier(), TaskKind::Classification, K::Polynomial, F::C, "poly kernel classifier spec");
  ker(m::sigmoid_kernel_classifier(), TaskKind::Classification, K::Sigmoid, F::C, "sigmoid kernel classifier spec");

  auto bay = [&](const m::Model& model, TaskKind t, lymph::BayesLikelihood l, const std::string& n) {
    const auto s = spec(model);
    const auto* o = std::get_if<lymph::BayesFamilyOptions>(&s.options);
    check(s.task == t && s.family == ModelFamily::Bayes && o && o->likelihood == l, n);
  };
  using B = lymph::BayesLikelihood;
  bay(m::gaussian_nb_classifier(), TaskKind::Classification, B::Gaussian, "gaussian nb classifier spec");
  bay(m::gaussian_nb_regressor(), TaskKind::Regression, B::Gaussian, "gaussian nb regressor spec");
  bay(m::bernoulli_nb_classifier(), TaskKind::Classification, B::Bernoulli, "bernoulli nb classifier spec");
  bay(m::bernoulli_nb_regressor(), TaskKind::Regression, B::Bernoulli, "bernoulli nb regressor spec");
  bay(m::multinomial_nb_classifier(), TaskKind::Classification, B::Multinomial, "multinomial nb classifier spec");
  bay(m::complement_nb_classifier(), TaskKind::Classification, B::Complement, "complement nb classifier spec");
  bay(m::multinomial_nb_regressor(), TaskKind::Regression, B::Multinomial, "multinomial nb regressor spec");
}

int main() {
  const Data d = make_data();
  factory_specs();
  supervised_differential(d);
  transformer_differential(d);
  std::cout << (failures == 0 ? "lymph classic delegation: all checks passed" : "lymph classic delegation: failed")
            << '\n';
  return failures == 0 ? 0 : 1;
}

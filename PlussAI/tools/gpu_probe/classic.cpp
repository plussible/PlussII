// Runs every classic-ML surface with its data on a chosen platform and says what happens.
#include <pluss/ai/ml.h>

#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>

namespace nj = pluss::ai::nodej;
namespace ly = pluss::ai::lymph;
namespace prep = pluss::ai::nodej::prep;
using pluss::ScalarType;
using pluss::Series;

namespace {

std::string clean(std::string s) {
  for (char& c : s) if (c == '\n') c = ' ';
  return s.substr(0, 150);
}

// Lifts PLUSS_CUDA_FORBID_CPU_MATERIALIZATION while it lives.
struct ReadBack {
  static constexpr const char* kName = "PLUSS_CUDA_FORBID_CPU_MATERIALIZATION";
  const char* held = std::getenv(kName);
  const std::string value = held ? held : "";
  ReadBack() { unsetenv(kName); }
  ~ReadBack() { if (!value.empty()) setenv(kName, value.c_str(), 1); }
};

void run(const std::string& name, const std::function<Series()>& body) {
  std::cout << name << " | ";
  try {
    const Series out = body();
    if (out.defined()) {
      const ReadBack reading;  // the probe reads the answer on the CPU; only the model is held to the strict rule
      const double check = out.to(pluss::pCPU).to(ScalarType::Float64).sum().item<double>();
      std::cout << "OK out=" << (out.platform() == pluss::pCPU ? "cpu" : "gpu") << (std::isfinite(check) ? "" : " NONFINITE");
    } else {
      std::cout << "OK";
    }
  } catch (const pluss::Error& e) {
    std::cout << "FAIL " << clean(e.message());
    if (std::getenv("PROBE_TRACE")) std::cerr << e.what() << std::endl;
  } catch (const std::exception& e) {
    std::cout << "FAIL " << clean(e.what());
  }
  std::cout << std::endl;
}

void need(const nj::Status& s) {
  if (!s.ok()) throw std::runtime_error(std::string(s.message));
}
template <class T>
T take(nj::StatusOr<T> v) {
  need(v.status());
  return v.move_value();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string target = argc > 1 ? argv[1] : "cpu";
  const auto place = [&](const Series& s) { return target == "mps" ? s.to(pluss::pMPS) : target == "cuda" ? s.to(pluss::pCUDA) : s; };

  const std::int64_t n = 60, p = 4;
  const Series x0 = (pluss::series::arange(0, static_cast<double>(n * p), 1) * 0.7731).sin().abs().reshape({n, p});
  const Series x1 = x0.to(ScalarType::Float32);
  const Series yr1 = (x1.slice(1, 0, 1).reshape({n}) * 2.0 + x1.slice(1, 1, 2).reshape({n}));
  const Series yc1 = yr1.gt(yr1.mean()).to(ScalarType::Float32);

  const Series x = place(x1), yr = place(yr1), yc = place(yc1);
  nj::LabeledBatch reg, cls;
  reg.features.x = x; reg.y = yr;
  cls.features.x = x; cls.y = yc;
  const nj::FeatureBatch f{x};

  const auto model = [&](const std::string& name, ly::models::Model m, const nj::LabeledBatch& b) {
    run("model " + name, [&]() -> Series { return m.learn(b).infer(b.features); });
  };
  namespace m = ly::models;
  nj::EnsembleFamilyOptions small; small.learners = 5;
  nj::NeighborFamilyOptions radius; radius.radius = 0.5;
  model("linear_regression", m::linear::linear_regression(), reg);
  model("logistic_regression", m::linear::logistic_regression(), cls);
  model("hinge_classifier", m::linear::hinge_classifier(), cls);
  model("decision_tree_regressor", m::tree::decision_tree_regressor(), reg);
  model("decision_tree_classifier", m::tree::decision_tree_classifier(), cls);
  model("random_forest_regressor", m::ensemble::random_forest_regressor(small), reg);
  model("random_forest_classifier", m::ensemble::random_forest_classifier(small), cls);
  model("bagging_classifier", m::ensemble::bagging_classifier(small), cls);
  model("gradient_boost_regressor", m::ensemble::gradient_boost_regressor(small), reg);
  model("gradient_boost_classifier", m::ensemble::gradient_boost_classifier(small), cls);
  model("adaboost_classifier", m::ensemble::adaboost_classifier(small), cls);
  model("knn_regressor", m::neighbor::knn_regressor(), reg);
  model("knn_classifier", m::neighbor::knn_classifier(), cls);
  model("radius_neighbors_regressor", m::neighbor::radius_neighbors_regressor(radius), reg);
  model("svm_regressor", m::kernel::svm_regressor(), reg);
  model("svm_classifier", m::kernel::svm_classifier(), cls);
  model("nu_svm_classifier", m::kernel::nu_svm_classifier(), cls);
  model("rbf_kernel_regressor", m::kernel::rbf_kernel_regressor(), reg);
  model("gaussian_nb_classifier", m::bayes::gaussian_nb_classifier(), cls);
  model("gaussian_nb_regressor", m::bayes::gaussian_nb_regressor(), reg);
  model("bernoulli_nb_classifier", m::bayes::bernoulli_nb_classifier(), cls);
  model("multinomial_nb_classifier", m::bayes::multinomial_nb_classifier(), cls);
  model("complement_nb_classifier", m::bayes::complement_nb_classifier(), cls);
  run("model kmeans", [&]() -> Series { nj::ClusterFamilyOptions o; o.clusters = 3; auto k = m::cluster::kmeans(o); return k.learn_map(f); });
  run("model pca", [&]() -> Series { nj::DecomposeFamilyOptions o; o.components = 2; auto k = m::decompose::pca(o); return k.learn_map(f); });
  run("model one_class_svm", [&]() -> Series { auto k = m::kernel::one_class_svm(); return k.learn_map(f); });
  run("model isolation_detector", [&]() -> Series { auto k = m::detect::isolation_detector(); return k.learn_map(f); });

  const auto stage = [&](const std::string& name, auto t) {
    run("prep " + name, [&]() -> Series { return take(t.learn_map(f)); });
  };
  stage("StandardScaler", prep::StandardScaler{});
  stage("MinMaxScaler", prep::MinMaxScaler{});
  stage("RobustScaler", prep::RobustScaler{});
  stage("MaxAbsScaler", prep::MaxAbsScaler{});
  stage("SimpleImputer", prep::SimpleImputer{});
  stage("NeighborImputer", prep::NeighborImputer{});
  stage("IterativeImputer", prep::IterativeImputer{});
  stage("VectorNormalizer", prep::VectorNormalizer{});
  stage("QuantileMap", prep::QuantileMap{});
  stage("PowerMap", prep::PowerMap{});
  stage("ThresholdBinarizer", prep::ThresholdBinarizer{});
  stage("PolynomialLift", prep::PolynomialLift{});
  const Series codes = place((x1.slice(1, 0, 2) * 3.0).floor().to(ScalarType::Int64).to(ScalarType::Float32));
  const auto encode = [&](const std::string& name, auto t) {
    run("encoder " + name, [&]() -> Series { return take(t.learn_map(nj::FeatureBatch{codes})); });
  };
  encode("OneHotEncoder", prep::OneHotEncoder{});
  encode("OrdinalEncoder", prep::OrdinalEncoder{});
  encode("FrequencyEncoder", prep::FrequencyEncoder{});
  encode("BaseNEncoder", prep::BaseNEncoder{});
  encode("HashingEncoder", prep::HashingEncoder{});
  run("encoder TargetEncoder", [&]() -> Series {
    prep::TargetEncoder t; need(t.learn_supervised(nj::FeatureBatch{codes}, yr)); return take(t.map(nj::FeatureBatch{codes}));
  });
  run("encoder WOEEncoder", [&]() -> Series {
    prep::WOEEncoder t; need(t.learn_supervised(nj::FeatureBatch{codes}, yc)); return take(t.map(nj::FeatureBatch{codes}));
  });

  run("online classifier", [&]() -> Series {
    nj::online::OnlineLinearOptions oo; oo.family.objective = nj::LinearObjective::Logistic; nj::online::OnlineLinearClassifier o{oo}; need(o.learn(cls)); need(o.advance(cls)); return take(o.infer(f));
  });
  run("online regressor", [&]() -> Series {
    nj::online::OnlineLinearRegressor o; need(o.learn(reg)); need(o.advance(reg)); return take(o.infer(f));
  });
  run("metrics classification", [&]() -> Series { return take(nj::classification_metrics(yc, yc)); });
  run("metrics regression", [&]() -> Series { return take(nj::regression_metrics(yr, yr)); });
  run("metrics threshold_curve", [&]() -> Series { return take(nj::threshold_curve(yr, yc)).precision; });
  run("split holdout+slice", [&]() -> Series {
    auto s = take(nj::strat_holdout_split(yc)); return take(nj::slice_labeled_batch(cls, place(s.train_indices))).features.x;
  });
  run("balance balance_rows", [&]() -> Series { return take(nj::balance_rows(cls, nj::BalanceTarget{})).features.x; });
  run("select variance_prune", [&]() -> Series { take(nj::variance_prune(f)); return pluss::series::undefined(); });
  run("select rank_features", [&]() -> Series { take(nj::rank_features(cls)); return pluss::series::undefined(); });
  run("select f_score_rank", [&]() -> Series { return take(nj::f_score_rank(cls)); });
  run("neighbor SpatialIndex", [&]() -> Series { return take(take(nj::SpatialIndex::build(x)).query_k(x, 3)).indices; });
}

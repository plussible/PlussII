// Runs every classic-ML surface with its data on a chosen platform and says what happens.
#include <pluss/ai/ml.h>
#include <pluss/mic.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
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

std::string only;  // run just the surfaces whose name contains this

// PROBE_GOLDEN=<folder> with PROBE_MODE=dump saves every surface's answer; with PROBE_MODE=compare it reports how far
// each answer is from the saved one. The saved answers come from the implementation before it was moved to Series.
std::string golden_path(const std::string& name) {
  std::string file = name;
  for (char& c : file) if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
  return std::string(std::getenv("PROBE_GOLDEN")) + "/" + file + ".bin";
}

std::string golden_step(const std::string& name, const std::vector<double>& values) {
  const char* folder = std::getenv("PROBE_GOLDEN");
  const char* mode = std::getenv("PROBE_MODE");
  if (!folder || !mode) return "";
  const std::string path = golden_path(name);
  if (std::string(mode) == "dump") {
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(values.data()),
                                                static_cast<std::streamsize>(values.size() * sizeof(double)));
    return " saved";
  }
  std::ifstream in(path, std::ios::binary);
  if (!in) return " NO-GOLDEN";
  std::vector<double> saved(values.size());
  in.read(reinterpret_cast<char*>(saved.data()), static_cast<std::streamsize>(values.size() * sizeof(double)));
  if (static_cast<std::size_t>(in.gcount()) != values.size() * sizeof(double)) return " SIZE-DIFFERS";
  double worst = 0.0;
  for (std::size_t i = 0; i < values.size(); ++i) {
    worst = std::max(worst, std::abs(values[i] - saved[i]) / (1.0 + std::abs(saved[i])));
  }
  if (worst > 1e-4 && std::getenv("PROBE_SHOW")) {
    std::cerr << name << ": differing positions (got / golden):";
    int shown = 0;
    for (std::size_t i = 0; i < values.size() && shown < 12; ++i) {
      if (std::abs(values[i] - saved[i]) / (1.0 + std::abs(saved[i])) > 1e-4) {
        std::cerr << ' ' << i << ':' << values[i] << '/' << saved[i];
        ++shown;
      }
    }
    std::cerr << std::endl;
  }
  return worst <= 1e-4 ? " MATCH(" + std::to_string(worst) + ")" : " DIFFERS(" + std::to_string(worst) + ")";
}

void run(const std::string& name, const std::function<Series()>& body) {
  if (name.find(only) == std::string::npos) return;
  std::cout << name << " | ";
  try {
    const Series out = body();
    if (out.defined()) {
      const ReadBack reading;  // the probe reads the answer on the CPU; only the model is held to the strict rule
      const Series flat = out.to(pluss::pCPU).to(ScalarType::Float64).contiguous().reshape({-1});
      const double check = flat.sum().item<double>();
      std::cout << "OK out=" << (out.platform() == pluss::pCPU ? "cpu" : "gpu") << (std::isfinite(check) ? "" : " NONFINITE")
                << golden_step(name, flat.items<double>());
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
  only = argc > 2 ? argv[2] : "";
  const auto place = [&](const Series& s) { return target == "mps" ? s.to(pluss::pMPS) : target == "cuda" ? s.to(pluss::pCUDA) : s; };

  if (only == "ops") {
    // What the tie-breaking and ordering operations return on this platform, against what the CPU defines.
    const auto show = [&](const char* name, const Series& s) {
      const Series h = s.to(pluss::pCPU).to(ScalarType::Float64).reshape({s.numel()});
      std::cout << name << ":";
      for (std::int64_t i = 0; i < h.numel(); ++i) std::cout << ' ' << h.select(0, i).item<double>();
      std::cout << '\n';
    };
    const Series tied = place(pluss::make_series(std::vector<double>{2, 1, 2, 1, 2, 1}, {6}, pluss::Config{}.with_dtype(ScalarType::Float64)));
    show("argsort asc stable   (1 3 5 0 2 4)", tied.argsort(0, false, true));
    show("argsort desc stable  (0 2 4 1 3 5)", tied.argsort(0, true, true));
    const Series flags = place(pluss::make_series(std::vector<double>{0, 1, 1, 0, 1, 1}, {6}, pluss::Config{}.with_dtype(ScalarType::Float64)));
    show("argmax first true    (1)", flags.to(ScalarType::Int64).argmax());
    show("argmax dim0          (1)", flags.argmax(0, false));
    const Series grid = place(pluss::make_series(std::vector<double>{3, 1, 1, 2, 2, 2, 5, 4, 4, 4, 9, 4}, {3, 4}, pluss::Config{}.with_dtype(ScalarType::Float64)));
    show("argmin dim1          (1 0 0)", grid.argmin(1, false));
    show("argmax dim1          (0 0 3)", grid.argmax(1, false));
    show("cumsum               (2 3 5 6 8 9)", tied.cumsum(0));
    show("min dim1 index tie   (1 0 0)", grid.min(1, false));
    return 0;
  }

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

  // Lymph computes on the CPU unless told otherwise
  ly::TrainOptions here;
  here.precision = ScalarType::Float32;
  if (target != "cpu") here.platform = ly::TrainPlatform::GPU;
  const auto model = [&](const std::string& name, ly::models::Model m, const nj::LabeledBatch& b) {
    run("model " + name, [&]() -> Series { return m.learn(b, here).infer(b.features); });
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
  run("model kmeans", [&]() -> Series { nj::ClusterFamilyOptions o; o.clusters = 3; auto k = m::cluster::kmeans(o); return k.learn_map(f, here); });
  run("model pca", [&]() -> Series { nj::DecomposeFamilyOptions o; o.components = 2; auto k = m::decompose::pca(o); return k.learn_map(f, here); });
  run("model one_class_svm", [&]() -> Series { auto k = m::kernel::one_class_svm(); return k.learn_map(f, here); });
  run("model isolation_detector", [&]() -> Series { auto k = m::detect::isolation_detector(); return k.learn_map(f, here); });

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
  // Lymph from a DataFrame, as a user would: the DataFrame stays on the CPU and Lymph places what it extracts.
  {
    using pluss::table::DataFrame;
    using pluss::table::Shelf;
    std::vector<std::pair<std::string, Shelf>> columns{};
    for (std::int64_t c = 0; c < p; ++c) {
      columns.emplace_back("x" + std::to_string(c), Shelf(x1.select(1, c).contiguous()));
    }
    columns.emplace_back("y", Shelf(yc1));
    const DataFrame frame(columns);
    ly::DataFrameBatchOptions dopts{.feature_names = {"x0", "x1", "x2", "x3"}, .label_feature = "y"};
    ly::AssessOptions assess{};
    assess.metrics = {ly::MetricKind::Accuracy, ly::MetricKind::F1};
    ly::TrainOptions quick = here;
    quick.max_iterations = 100;
    const auto tree = [] { return m::decision_tree_classifier({.max_depth = 3}); };
    run("lymph frame learn+infer", [&]() -> Series { return tree().learn(frame, dopts, quick).infer(frame, dopts); });
    run("lymph cross_validate", [&]() -> Series {
      return ly::selection::stratified().folds(2).shuffle(false).workers(1).run(tree(), frame, dopts, quick, assess).mean.values;
    });
    run("lymph assess", [&]() -> Series { return tree().learn(cls, here).assess(cls, assess).values; });
    run("lymph permutation_importance", [&]() -> Series {
      return ly::features::permutation_importance(tree().learn(cls, here), cls, ly::MetricKind::Accuracy,
                                                  ly::features::PermutationOptions{.repeats = 2}).importances_mean;
    });
    run("lymph rfe", [&]() -> Series {
      ly::features::RFEOptions o{}; o.n_features_to_select = 2; o.importance_repeats = 2; o.train_options = here;
      return ly::features::rfe(tree(), cls, ly::MetricKind::Accuracy, o).final_model.infer(ly::features::take_features(cls.features, {0, 1}));
    });
    run("lymph holdout_split", [&]() -> Series {
      return ly::selection::holdout().test_size(0.25).stratify(cls.y).seed(11).split(cls).train_batch.features.x;
    });
    run("lymph grid search", [&]() -> Series {
      const std::vector<ly::selection::GridAxis> axes = {{.name = "max_depth", .values = {2.0, 3.0}}};
      const auto make_model = [](const ly::selection::GridPoint& point) {
        return m::decision_tree_classifier({.max_depth = static_cast<std::int64_t>(point.at("max_depth"))});
      };
      ly::selection::CrossValOptions cv{};
      cv.plan = ly::CVPlanKind::CrossVal;
      cv.folds = 2;
      cv.shuffle = false;
      auto tuned = ly::selection::grid(axes, cv).run(make_model, cls, quick, ly::AssessOptions{}, ly::MetricKind::Accuracy,
                                                       ly::TuneObjectivePolicy::Maximize, ly::selection::FitOptions{.fit_top = 1});
      return tuned.best().infer(cls.features);
    });
    run("lymph spotcheck", [&]() -> Series {
      ly::models::Builder registry = m::build({{"bayes", m::gaussian_nb_classifier()}, {"tree", m::decision_tree_classifier({.max_depth = 2})}});
      ly::selection::CrossValOptions cv{};
      cv.folds = 2;
      cv.shuffle = false;
      cv.max_parallel = 1;
      auto ranked = ly::selection::suite(registry).strategy("plain", quick).run(
          cls, cv, ly::AssessOptions{}, ly::MetricKind::Accuracy, ly::TuneObjectivePolicy::Maximize,
          ly::selection::FitOptions{.fit_top = 1, .fit_bottom = 1});
      return ranked.best().infer(cls.features);
    });
    run("lymph staged prep+model", [&]() -> Series {
      auto staged = m::logistic_regression({.fit_intercept = true});
      staged.standard_scaler();
      return staged.learn(cls, quick).infer(cls.features);
    });
    run("lymph unsupervised kmeans", [&]() -> Series { return m::kmeans({.clusters = 3}).learn_map(f, quick); });
    run("lymph balance (reuse rows)", [&]() -> Series {
      ly::TrainOptions o = quick;
      o.balance = ly::balance::equalize_reuse_rows();
      return tree().learn(cls, o).infer(cls.features);
    });
    run("lymph balance (blend neighbors)", [&]() -> Series {
      ly::TrainOptions o = quick;
      o.balance = ly::balance::equalize_blend_neighbors(3);
      return tree().learn(cls, o).infer(cls.features);
    });
    run("lymph detect isolation", [&]() -> Series {
      return ly::models::detect::model(m::isolation_detector()).run(f, here).labels();
    });
  }

  run("neighbor SpatialIndex", [&]() -> Series { return take(take(nj::SpatialIndex::build(x)).query_k(x, 3)).indices; });
}

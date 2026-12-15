// pluss::ai::classic fit / predict timing on data written by classic_vs_sklearn.py.
//
//   classic_bench <data directory> <output directory> [case ...]
//
// Prints one JSON object per line: {"lib":"pluss","case":"forest_clf","fit_ms":..,"predict_ms":..,"reps":..}
// and writes each case's predictions (or transformed matrix) to <output directory>/<case>.f64 so the Python driver
// scores both libraries with the same metric code. Times are medians of repeated calls after one warm-up call.
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace cls = pluss::ai::classic;

namespace {

const pluss::Config f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

std::vector<double> read_f64(const std::string &path) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) { std::fprintf(stderr, "cannot open %s\n", path.c_str()); std::exit(2); }
  const auto bytes = static_cast<std::size_t>(in.tellg());
  in.seekg(0);
  std::vector<double> v(bytes / sizeof(double));
  in.read(reinterpret_cast<char *>(v.data()), static_cast<std::streamsize>(bytes));
  return v;
}

void write_f64(const std::string &path, const std::vector<double> &v) {
  std::ofstream out(path, std::ios::binary);
  out.write(reinterpret_cast<const char *>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(double)));
}

struct Data { // one dataset: row-major features and the target
  pluss::Series xtr, ytr, xte, yte;
};

Data load(const std::string &dir, const std::string &name, std::int64_t d) {
  auto make = [&](const char *part, bool matrix) {
    auto v = read_f64(dir + "/" + name + "_" + part + ".f64");
    const std::vector<std::int64_t> flat{static_cast<std::int64_t>(v.size())};
    auto s = pluss::make_series(v, std::span<const std::int64_t>(flat), f64);
    return matrix ? s.reshape({static_cast<std::int64_t>(v.size()) / d, d}) : s;
  };
  return Data{make("Xtr", true), make("ytr", false), make("Xte", true), make("yte", false)};
}

double median_ms(int reps, const std::function<void()> &fn) {
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    const auto t0 = std::chrono::steady_clock::now();
    fn();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}

std::vector<double> to_vec(const pluss::Series &s) {
  auto flat = s.reshape({-1}).to(pluss::ScalarType::Float64).contiguous();
  return flat.items<double>();
}

void report(const std::string &out, const std::string &name, double fit, double pred, int reps, const pluss::Series &result) {
  write_f64(out + "/" + name + ".f64", to_vec(result));
  std::printf("{\"lib\":\"pluss\",\"case\":\"%s\",\"fit_ms\":%.4f,\"predict_ms\":%.4f,\"reps\":%d}\n", name.c_str(), fit, pred, reps);
  std::fflush(stdout);
}

template <class Base, class Make>
void supervised(const std::string &out, const std::string &name, const Data &d, int reps, Make make) {
  cls::LabeledBatch train{};
  train.features.x = d.xtr; train.y = d.ytr;
  cls::FeatureBatch test{};
  test.x = d.xte;
  {
    auto m = make(); // warm-up and correctness
    if (!m.ok() || !m.value()->learn(train).ok()) { std::fprintf(stderr, "%s: fit failed\n", name.c_str()); return; }
  }
  std::unique_ptr<Base> model;
  const double fit = median_ms(reps, [&] {
    auto m = make();
    (void)m.value()->learn(train);
    model = std::move(m.value());
  });
  pluss::Series pred = pluss::series::undefined();
  const double predict = median_ms(reps, [&] { pred = model->infer(test).value(); });
  report(out, name, fit, predict, reps, pred);
}

void classifier(const std::string &out, const std::string &name, const Data &d, int reps, const cls::ModelSpec &spec) {
  supervised<cls::ClassifierBase>(out, name, d, reps, [&] { return cls::make_classifier(spec); });
}
void regressor(const std::string &out, const std::string &name, const Data &d, int reps, const cls::ModelSpec &spec) {
  supervised<cls::RegressorBase>(out, name, d, reps, [&] { return cls::make_regressor(spec); });
}

// Unsupervised transformers (clustering, PCA): fit on the training matrix, map the same matrix.
void transformer(const std::string &out, const std::string &name, const pluss::Series &x, int reps, const cls::ModelSpec &spec) {
  cls::FeatureBatch batch{};
  batch.x = x;
  std::unique_ptr<cls::TransformerBase> model;
  const double fit = median_ms(reps, [&] {
    auto m = cls::make_transformer(spec);
    (void)m.value()->learn(batch);
    model = std::move(m.value());
  });
  pluss::Series mapped = pluss::series::undefined();
  const double predict = median_ms(reps, [&] { mapped = model->map(batch).value(); });
  report(out, name, fit, predict, reps, mapped);
}

// Preprocessing stage: fit_ms is learn_map (fit and transform), predict_ms is a second map on the learned stage.
template <class Add>
void prep(const std::string &out, const std::string &name, const pluss::Series &x, int reps, Add add) {
  cls::FeatureBatch batch{};
  batch.x = x;
  cls::Flow flow;
  const double fit = median_ms(reps, [&] {
    flow = cls::Flow{};
    add(flow);
    (void)flow.learn_map(batch);
  });
  pluss::Series mapped = pluss::series::undefined();
  const double predict = median_ms(reps, [&] { mapped = flow.map(batch).value(); });
  report(out, name, fit, predict, reps, mapped);
}

cls::ModelSpec linear(cls::TaskKind t, cls::LinearObjective o) {
  cls::LinearFamilyOptions l{};
  l.objective = o;
  l.regularization = cls::RegularizationKind::None;
  return {t, cls::ModelFamily::Linear, l};
}
cls::ModelSpec tree(cls::TaskKind t, cls::TreeCriterion c) {
  cls::TreeFamilyOptions o{};
  o.criterion = c;
  return {t, cls::ModelFamily::Tree, o};
}
cls::ModelSpec ensemble(cls::TaskKind t, cls::EnsembleMethod m, std::int64_t learners, double learning_rate = 0.1) {
  cls::EnsembleFamilyOptions o{};
  o.method = m;
  o.learners = learners;
  o.learning_rate = learning_rate;
  return {t, cls::ModelFamily::Ensemble, o};
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 3) { std::fprintf(stderr, "usage: classic_bench <data dir> <output dir> [case ...]\n"); return 2; }
  const std::string dir = argv[1], out = argv[2];
  std::vector<std::string> only(argv + 3, argv + argc);
  auto want = [&](const std::string &n) { return only.empty() || std::find(only.begin(), only.end(), n) != only.end(); };

  const auto reg = load(dir, "reg", 20);
  const auto clf = load(dir, "clf", 20);
  const auto small = load(dir, "small", 20); // kernel machines scale quadratically: a smaller sample
  const auto blobs = load(dir, "blobs", 10);
  const auto prepx = load(dir, "prep", 12).xtr;
  using T = cls::TaskKind;

  if (want("linear_reg")) regressor(out, "linear_reg", reg, 7, linear(T::Regression, cls::LinearObjective::LeastSquares));
  if (want("logistic_clf")) classifier(out, "logistic_clf", clf, 5, linear(T::Classification, cls::LinearObjective::Logistic));
  if (want("tree_clf")) classifier(out, "tree_clf", clf, 5, tree(T::Classification, cls::TreeCriterion::Gini));
  if (want("tree_reg")) regressor(out, "tree_reg", reg, 5, tree(T::Regression, cls::TreeCriterion::Mse));
  if (want("forest_clf")) classifier(out, "forest_clf", clf, 3, ensemble(T::Classification, cls::EnsembleMethod::RandomForest, 100));
  if (want("forest_reg")) regressor(out, "forest_reg", reg, 3, ensemble(T::Regression, cls::EnsembleMethod::RandomForest, 100));
  if (want("boost_clf")) classifier(out, "boost_clf", clf, 3, ensemble(T::Classification, cls::EnsembleMethod::GradientBoost, 100));
  if (want("boost_reg")) regressor(out, "boost_reg", reg, 3, ensemble(T::Regression, cls::EnsembleMethod::GradientBoost, 100));
  if (want("adaboost_clf")) classifier(out, "adaboost_clf", clf, 3, ensemble(T::Classification, cls::EnsembleMethod::AdaBoost, 50, 1.0));
  if (want("bagging_clf")) classifier(out, "bagging_clf", clf, 3, ensemble(T::Classification, cls::EnsembleMethod::Bagging, 50));
  if (want("knn_clf")) classifier(out, "knn_clf", clf, 5, cls::ModelSpec{T::Classification, cls::ModelFamily::Neighbor, cls::NeighborFamilyOptions{}});
  if (want("knn_reg")) regressor(out, "knn_reg", reg, 5, cls::ModelSpec{T::Regression, cls::ModelFamily::Neighbor, cls::NeighborFamilyOptions{}});
  if (want("bayes_clf")) classifier(out, "bayes_clf", clf, 7, cls::ModelSpec{T::Classification, cls::ModelFamily::Bayes, cls::BayesFamilyOptions{}});
  if (want("svm_clf")) classifier(out, "svm_clf", small, 3, cls::ModelSpec{T::Classification, cls::ModelFamily::Kernel, cls::KernelFamilyOptions{}});
  if (want("kmeans")) {
    cls::ClusterFamilyOptions o{};
    o.clusters = 8; o.restarts = 4; o.max_iterations = 300;
    transformer(out, "kmeans", blobs.xtr, 5, cls::ModelSpec{T::Transform, cls::ModelFamily::Cluster, o});
  }
  if (want("pca")) {
    cls::DecomposeFamilyOptions o{};
    o.components = 5;
    transformer(out, "pca", clf.xtr, 5, cls::ModelSpec{T::Transform, cls::ModelFamily::Decompose, o});
  }
  if (want("standard_scaler")) prep(out, "standard_scaler", prepx, 7, [](cls::Flow &f) { (void)f.add_standard_scaler(); });
  if (want("minmax_scaler")) prep(out, "minmax_scaler", prepx, 7, [](cls::Flow &f) { (void)f.add_minmax_scaler(); });
  if (want("robust_scaler")) prep(out, "robust_scaler", prepx, 7, [](cls::Flow &f) { (void)f.add_robust_scaler(); });
  if (want("maxabs_scaler")) prep(out, "maxabs_scaler", prepx, 7, [](cls::Flow &f) { (void)f.add_maxabs_scaler(); });
  if (want("quantile_map")) prep(out, "quantile_map", prepx, 5, [](cls::Flow &f) { (void)f.add_quantile_map(); });
  if (want("power_map")) prep(out, "power_map", prepx, 3, [](cls::Flow &f) { (void)f.add_power_map(); });
  if (want("polynomial_lift")) prep(out, "polynomial_lift", prepx, 5, [](cls::Flow &f) { (void)f.add_polynomial_lift(); });
  return 0;
}

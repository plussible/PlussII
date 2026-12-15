// Gradient boosting and AdaBoost reach scikit-learn's level on a fixed noisy dataset: the trees are shallow
// (depth 3 for gradient boosting, a stump for the AdaBoost classifier), not grown until they interpolate the noise.
#include <pluss/ai/ml.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

#ifdef PLUSS_AI_HAS_CATCH2
#include <catch2/catch_test_macros.hpp>
#endif

namespace {

using pluss::Config;
using pluss::ScalarType;
using pluss::Series;
using namespace pluss::ai::nodej;

Config f64() { return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU); }

struct Rng {
  std::uint64_t s;
  double uniform() {
    s = s * 6364136223846793005ULL + 1442695040888963407ULL;
    return static_cast<double>(s >> 11) / 9007199254740992.0;
  }
  double normal() {
    const double u = std::max(uniform(), 1e-12), v = uniform();
    return std::sqrt(-2.0 * std::log(u)) * std::cos(6.283185307179586 * v);
  }
};

struct Data {
  Series x, y;
  std::vector<double> truth;
};

// Friedman's first problem: five informative columns, five noise columns, Gaussian noise of sd 1.
Data friedman(std::int64_t n, std::uint64_t seed, bool binary) {
  Rng rng{seed};
  std::vector<double> x(static_cast<std::size_t>(n) * 10), y(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    double* r = &x[static_cast<std::size_t>(i) * 10];
    for (int j = 0; j < 10; ++j) r[j] = rng.uniform();
    const double signal = 10.0 * std::sin(3.141592653589793 * r[0] * r[1]) + 20.0 * (r[2] - 0.5) * (r[2] - 0.5) + 10.0 * r[3] + 5.0 * r[4];
    const double noisy = signal + rng.normal();
    y[static_cast<std::size_t>(i)] = binary ? (noisy > 14.5 ? 1.0 : 0.0) : noisy;
  }
  Data d;
  d.x = pluss::make_series(x, {n, 10}, f64());
  d.y = pluss::make_series(y, {n}, f64());
  d.truth = y;
  return d;
}

std::vector<double> predict(const Data& train, const Data& test, TaskKind task, EnsembleFamilyOptions o, bool& ok) {
  ModelSpec spec{.task = task, .family = ModelFamily::Ensemble, .options = o};
  const LabeledBatch fit{.features = FeatureBatch{.x = train.x, .layout = ObservationLayout::Rows}, .y = train.y};
  const FeatureBatch query{.x = test.x, .layout = ObservationLayout::Rows};
  ok = false;
  if (task == TaskKind::Regression) {
    auto m = make_regressor(spec);
    if (!m.ok() || !m.value()->learn(fit).ok()) return {};
    auto p = m.value()->infer(query);
    if (!p.ok()) return {};
    ok = true;
    return p.value().to(pluss::pCPU, ScalarType::Float64).host<double>();
  }
  auto m = make_classifier(spec);
  if (!m.ok() || !m.value()->learn(fit).ok()) return {};
  auto p = m.value()->infer(query);
  if (!p.ok()) return {};
  ok = true;
  return p.value().to(pluss::pCPU, ScalarType::Float64).host<double>();
}

double r2(const std::vector<double>& pred, const std::vector<double>& truth) {
  double mean = 0.0;
  for (double v : truth) mean += v;
  mean /= static_cast<double>(truth.size());
  double res = 0.0, tot = 0.0;
  for (std::size_t i = 0; i < truth.size(); ++i) {
    res += (truth[i] - pred[i]) * (truth[i] - pred[i]);
    tot += (truth[i] - mean) * (truth[i] - mean);
  }
  return 1.0 - res / tot;
}

double accuracy(const std::vector<double>& pred, const std::vector<double>& truth) {
  std::size_t hit = 0;
  for (std::size_t i = 0; i < truth.size(); ++i) hit += (pred[i] >= 0.5) == (truth[i] >= 0.5);
  return static_cast<double>(hit) / static_cast<double>(truth.size());
}

bool run_checks(std::ostream* err) {
  bool ok = false;
  {
    const Data train = friedman(1500, 1, false), test = friedman(1000, 2, false);
    EnsembleFamilyOptions o{.method = EnsembleMethod::GradientBoost, .learners = 100};
    const double shallow = r2(predict(train, test, TaskKind::Regression, o, ok), test.truth);
    if (!ok) { if (err) *err << "gradient boost regressor failed\n"; return false; }
    o.max_depth = -1;
    const double deep = r2(predict(train, test, TaskKind::Regression, o, ok), test.truth);
    if (err) *err << "boost_reg default R2 " << shallow << ", unlimited depth R2 " << deep << "\n";
    // scikit-learn's GradientBoostingRegressor (100 trees, depth 3) scores about 0.90 here.
    if (!(shallow > 0.86)) { if (err) *err << "gradient boost regressor R2 too low\n"; return false; }
    if (!(shallow > deep + 0.1)) { if (err) *err << "depth-3 boosting should beat interpolating trees\n"; return false; }
  }
  {
    const Data train = friedman(1500, 3, true), test = friedman(1000, 4, true);
    EnsembleFamilyOptions o{.method = EnsembleMethod::GradientBoost, .learners = 100};
    const double shallow = accuracy(predict(train, test, TaskKind::Classification, o, ok), test.truth);
    if (!ok) { if (err) *err << "gradient boost classifier failed\n"; return false; }
    o.max_depth = -1;
    const double deep = accuracy(predict(train, test, TaskKind::Classification, o, ok), test.truth);
    if (err) *err << "boost_clf default accuracy " << shallow << ", unlimited depth " << deep << "\n";
    if (!(shallow > 0.9)) { if (err) *err << "gradient boost classifier accuracy too low\n"; return false; }
    if (!(shallow > deep)) { if (err) *err << "depth-3 boosting should beat interpolating trees\n"; return false; }
  }
  {
    // The default AdaBoost classifier base learner is a stump, as in scikit-learn; an explicit depth overrides it.
    const Data train = friedman(1500, 5, true), test = friedman(1000, 6, true);
    EnsembleFamilyOptions o{.method = EnsembleMethod::AdaBoost, .learners = 50, .learning_rate = 1.0};
    const auto stump = predict(train, test, TaskKind::Classification, o, ok);
    if (!ok) { if (err) *err << "adaboost classifier failed\n"; return false; }
    o.max_depth = 1;
    const auto explicit_stump = predict(train, test, TaskKind::Classification, o, ok);
    if (stump != explicit_stump) { if (err) *err << "default AdaBoost depth should be 1\n"; return false; }
    o.max_depth = -2 - 1;
    ModelSpec bad{.task = TaskKind::Classification, .family = ModelFamily::Ensemble, .options = o};
    auto m = make_classifier(bad);
    const LabeledBatch fit{.features = FeatureBatch{.x = train.x, .layout = ObservationLayout::Rows}, .y = train.y};
    if (m.ok() && m.value()->learn(fit).ok()) { if (err) *err << "depth below -2 should be rejected\n"; return false; }
  }
  return true;
}

} // namespace

#ifdef PLUSS_AI_HAS_CATCH2
TEST_CASE("boosting reaches scikit-learn level on noisy data") { REQUIRE(run_checks(&std::cerr)); }
#else
int main() {
  if (!run_checks(&std::cerr)) return 1;
  std::cout << "nodej_boosting_quality_test passed\n";
  return 0;
}
#endif

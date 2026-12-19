// lymph's permutation importance and recursive feature elimination against a by-hand run of classic.
//
// The permutation of each (feature, repeat) cell is rebuilt here from the same seed rule, the permuted matrix is
// scored with classic's own inference, and the drop in score must equal what lymph reports exactly.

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
namespace ft = pluss::ai::lymph::features;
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

// Columns 0 and 1 carry the label; columns 2 and 3 are noise.
static lymph::LabeledBatch make_batch(std::int64_t n, bool regression, std::uint64_t seed) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::series::randn({n, 4}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  const Series s = 2.0 * b.features.x.select(1, 0) + b.features.x.select(1, 1);
  b.y = regression ? s : (s > 0.0).to(ScalarType::Float64);
  return b;
}

// The matrix with `feature` shuffled by lymph's own permutation for (feature, repeat).
static Series permuted_by_hand(const Series& x, std::int64_t feature, std::int64_t repeat, const lymph::RandomState& random) {
  const std::uint64_t base = random.deterministic ? random.seed : ft::detail::splitmix64_(random.seed ^ 0xa3f1c2b5ULL);
  const std::uint64_t seed = ft::detail::splitmix64_(base ^ (static_cast<std::uint64_t>(feature) * 0x9E3779B97F4A7C15ULL) ^
                                                   (static_cast<std::uint64_t>(repeat) * 0xD1B54A32D192ED03ULL));
  const auto perm = flat(ft::detail::random_permutation_(x.sizes()[0], seed, pluss::pCPU));
  std::vector<double> data = flat(x);
  const std::int64_t n = x.sizes()[0], d = x.sizes()[1];
  std::vector<double> out = data;
  for (std::int64_t i = 0; i < n; ++i) out[static_cast<std::size_t>(i * d + feature)] = data[static_cast<std::size_t>(static_cast<std::int64_t>(perm[static_cast<std::size_t>(i)]) * d + feature)];
  return pluss::make_series(out, {n, d}, f64);
}

static double accuracy(const std::vector<double>& truth, const std::vector<double>& predicted) {
  double right = 0;
  for (std::size_t i = 0; i < truth.size(); ++i) right += truth[i] == predicted[i] ? 1.0 : 0.0;
  return right / static_cast<double>(truth.size());
}

static void permutation_matches_by_hand() {
  const lymph::LabeledBatch batch = make_batch(150, false, 12);
  auto model = lymph::models::logistic_regression();
  model.learn_(batch);
  auto est = cls::make_classifier(model.model_spec().value()).move_value();
  check(est->learn(cls::LabeledBatch{{batch.features.x}, batch.y}).ok(), "classic fits");

  const lymph::RandomState random{.seed = 9, .deterministic = true};
  const std::int64_t repeats = 4;
  const auto result = ft::permutation_importance(model, batch, lymph::MetricKind::Accuracy, {.repeats = repeats, .random = random});
  const auto truth = flat(batch.y);
  const double baseline = accuracy(truth, flat(est->infer(cls::FeatureBatch{batch.features.x}).value()));
  const auto raw = flat(result.importances);
  const auto mean = flat(result.importances_mean);
  const auto stdev = flat(result.importances_std);
  check(raw.size() == static_cast<std::size_t>(repeats * 4), "one drop per repeat and feature");
  for (std::int64_t f = 0; f < 4; ++f) {
    double sum = 0;
    std::vector<double> drops;
    for (std::int64_t r = 0; r < repeats; ++r) {
      const Series px = permuted_by_hand(batch.features.x, f, r, random);
      const double drop = baseline - accuracy(truth, flat(est->infer(cls::FeatureBatch{px}).value()));
      check(raw[static_cast<std::size_t>(r * 4 + f)] == drop, "drop of feature " + std::to_string(f) + " repeat " + std::to_string(r) + " equals classic by hand");
      drops.push_back(drop);
      sum += drop;
    }
    const double m = sum / static_cast<double>(repeats);
    double var = 0;
    for (double d : drops) var += (d - m) * (d - m);
    check(std::fabs(mean[static_cast<std::size_t>(f)] - m) < 1e-12, "mean drop of feature " + std::to_string(f));
    check(std::fabs(stdev[static_cast<std::size_t>(f)] - std::sqrt(var / static_cast<double>(repeats))) < 1e-12,
          "spread of the drops of feature " + std::to_string(f) + " is the population standard deviation");
  }
  check(mean[0] > mean[2] && mean[1] > mean[3], "the informative features matter more than the noise ones");
  check(flat(ft::permutation_importance(model, batch, lymph::MetricKind::Accuracy, {.repeats = repeats, .random = random}).importances) == raw,
        "the same seed repeats the importances");
  check(flat(ft::permutation_importance(model, batch, lymph::MetricKind::Accuracy, {.repeats = repeats, .random = {.seed = 10}}).importances) != raw,
        "another seed gives other importances");
  check(model.infer(batch.features).numel() == 150, "the model is left as it was");

  // A score-based objective reads the model's scores. Log loss is a loss: shuffling an informative feature raises it.
  const auto ll = ft::permutation_importance(model, batch, lymph::MetricKind::LogLoss, {.repeats = 3, .random = random});
  const auto llm = flat(ll.importances_mean);
  const double base_ll = flat(model.assess_series(batch, {.metrics = {lymph::MetricKind::LogLoss}}))[0];
  check(std::isfinite(base_ll) && base_ll > 0 && base_ll < 1.0, "log loss of the baseline is a probability-based number");
  double hand = 0;
  for (std::int64_t r = 0; r < 3; ++r) {
    lymph::LabeledBatch permuted = batch;
    permuted.features.x = permuted_by_hand(batch.features.x, 0, r, random);
    hand += flat(model.assess_series(permuted, {.metrics = {lymph::MetricKind::LogLoss}}))[0] - base_ll;
  }
  check(std::fabs(llm[0] - hand / 3.0) < 1e-12 && llm[0] > 0, "a loss objective gives a positive importance equal to the rise in loss");
  const auto auc = flat(ft::permutation_importance(model, batch, lymph::MetricKind::RocAuc, {.repeats = 3, .random = random}).importances_mean);
  check(auc[0] > 0 && auc[0] < 0.6, "an AUC objective is the drop in AUC computed from scores");

  // A regression model and a minimised metric.
  const lymph::LabeledBatch rb = make_batch(120, true, 4);
  auto lin = lymph::models::linear_regression();
  lin.learn_(rb);
  const auto rimp = flat(ft::permutation_importance(lin, rb, lymph::MetricKind::Mse, {.repeats = 3, .random = random}).importances_mean);
  check(rimp[0] > 0.5 && rimp[1] > 0.1 && std::fabs(rimp[2]) < 1e-9 && std::fabs(rimp[3]) < 1e-9,
        "a linear model gives noise columns no importance and the signal columns a positive rise in error");

  // A custom scorer sees truth and predictions.
  const auto custom = ft::permutation_importance(
      model, batch,
      lymph::selection::make_scorer("hits", [](const Series& t, const Series& p) { return accuracy(flat(t), flat(p)); }, true),
      {.repeats = repeats, .random = random});
  check(flat(custom.importances) == raw, "a custom accuracy scorer matches the built-in one");

  try {
    (void)ft::permutation_importance(model, batch, lymph::MetricKind::Accuracy, {.repeats = 0});
    check(false, "zero repeats is refused");
  } catch (const pluss::Error&) {
  }
}

static void rfe_matches_by_hand() {
  const lymph::LabeledBatch batch = make_batch(160, false, 31);
  auto model = lymph::models::logistic_regression();
  const auto report = ft::rfe(model, batch, lymph::MetricKind::Accuracy, {.n_features_to_select = 2, .step = 1, .importance_repeats = 3});
  check(report.selected_feature_indices == std::vector<std::int64_t>({0, 1}), "rfe keeps the two informative columns");
  check(report.support == std::vector<bool>({true, true, false, false}), "support marks the survivors");
  check(report.ranking[0] == 1 && report.ranking[1] == 1 && report.ranking[2] >= 2 && report.ranking[3] >= 2 && report.ranking[2] != report.ranking[3],
        "survivors rank 1; the eliminated rank higher, the earlier the higher");

  // The final model is classic fitted on the surviving columns.
  const Series kept = batch.features.x.narrow_copy(1, 0, 2);
  auto est = cls::make_classifier(model.model_spec().value()).move_value();
  check(est->learn(cls::LabeledBatch{{kept}, batch.y}).ok(), "classic fits the surviving columns");
  check(flat(report.final_model.infer(lymph::FeatureBatch{kept})) == flat(est->infer(cls::FeatureBatch{kept}).value()),
        "the final model equals classic fitted on the surviving columns");
  check(report.final_score == accuracy(flat(batch.y), flat(est->infer(cls::FeatureBatch{kept}).value())), "final_score is its accuracy");

  // Default selection is half the columns; a larger step still stops on the target count.
  const auto half = ft::rfe(model, batch, lymph::MetricKind::Accuracy, {.importance_repeats = 2});
  check(half.selected_feature_indices.size() == 2, "the default is half the features");
  const auto big = ft::rfe(model, batch, lymph::MetricKind::Accuracy, {.n_features_to_select = 1, .step = 2, .importance_repeats = 2});
  check(big.selected_feature_indices.size() == 1, "a step larger than the gap stops at the target");
  const auto all = ft::rfe(model, batch, lymph::MetricKind::Accuracy, {.n_features_to_select = 4});
  check(all.selected_feature_indices.size() == 4 && all.ranking == std::vector<std::int64_t>({1, 1, 1, 1}), "selecting every feature eliminates none");
  try {
    (void)ft::rfe(model, batch, lymph::MetricKind::Accuracy, {.n_features_to_select = 9});
    check(false, "too many features to select is refused");
  } catch (const pluss::Error&) {
  }
}

int main() {
  permutation_matches_by_hand();
  rfe_matches_by_hand();
  std::cout << (failures == 0 ? "lymph classic features: all checks passed" : "lymph classic features: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

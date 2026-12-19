// The online, sparse and semi-supervised model families against a direct run of their core (classic) pieces.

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
namespace semi = pluss::ai::lymph::models::semi;
namespace sparse = pluss::ai::lymph::models::sparse;
namespace online = pluss::ai::lymph::models::online;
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

static lymph::LabeledBatch make_batch(std::int64_t n, int classes, std::uint64_t seed, double spread = 1.0) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::series::randn({n, 3}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  const Series s = b.features.x.select(1, 0) * spread;
  b.y = classes == 2 ? (s > 0.0).to(ScalarType::Float64) : (s > 0.6).to(ScalarType::Float64) + (s > -0.6).to(ScalarType::Float64);
  return b;
}

static lymph::LabeledBatch slice(const lymph::LabeledBatch& b, std::int64_t from, std::int64_t count) {
  lymph::LabeledBatch out{};
  out.features.x = b.features.x.narrow_copy(0, from, count);
  out.y = b.y.narrow_copy(0, from, count);
  return out;
}

static void online_matches_core() {
  const lymph::LabeledBatch all = make_batch(200, 2, 4);
  const lymph::LabeledBatch first = slice(all, 0, 100), second = slice(all, 100, 100);
  cls::online::OnlineLinearOptions logistic{};
  logistic.family.objective = cls::LinearObjective::Logistic;
  auto made = cls::online::make_online_linear_classifier(logistic);
  if (!made.ok()) { std::cout << "make failed: " << made.status().message << "\n"; ++failures; return; }
  auto core = made.move_value();
  online::OnlineLinearClassifier wrapped{};
  check(core.learn(cls::LabeledBatch{{first.features.x}, first.y}).ok(), "core learns");
  wrapped.learn_(first);
  check(flat(wrapped.infer_scores(second.features)) == flat(core.infer_scores(cls::FeatureBatch{second.features.x}).value()), "online scores equal the core after learn");
  check(core.advance(cls::LabeledBatch{{second.features.x}, second.y}).ok(), "core advances");
  wrapped.advance_(second);
  check(flat(wrapped.infer(all.features)) == flat(core.infer(cls::FeatureBatch{all.features.x}).value()), "online predictions equal the core after advance");
    check(wrapped.seen_samples() == core.seen_samples(), "seen_samples equals the core's count");
  // Advancing in two halves is not the same as learning once, but must still classify the data.
  double right = 0;
  const auto p = flat(wrapped.infer(all.features)), y = flat(all.y);
  for (std::size_t i = 0; i < y.size(); ++i) right += p[i] == y[i];
  check(right / 200.0 > 0.85, "the online model learned the rule");
  // A frame path with named columns picks columns by name.
  const pluss::table::DataFrame frame({{"f0", pluss::table::Shelf(all.features.x.select(1, 0))},
                                       {"f1", pluss::table::Shelf(all.features.x.select(1, 1))},
                                       {"f2", pluss::table::Shelf(all.features.x.select(1, 2))}});
  online::OnlineLinearClassifier named{};
  named.learn_(frame, all.y);
  online::OnlineLinearClassifier by_batch{};
  by_batch.learn_(all);
  check(flat(named.infer_scores(frame)) == flat(by_batch.infer_scores(all.features)), "learning from a frame equals learning from its matrix");
}

static void sparse_matches_dense() {
  lymph::LabeledBatch batch = make_batch(160, 2, 8, 2.0);
  const auto x = flat(batch.features.x);
  std::vector<std::int64_t> rows, cols;
  std::vector<double> values;
  for (std::int64_t i = 0; i < 160; ++i)
    for (std::int64_t j = 0; j < 3; ++j) {
      const double v = x[static_cast<std::size_t>(i * 3 + j)];
      if (std::fabs(v) > 0.3) {  // a genuinely sparse pattern: the rest are implicit zeros
        rows.push_back(i);
        cols.push_back(j);
        values.push_back(v);
      }
    }
  // The dense matrix with the same zeros.
  std::vector<double> dense(x.size(), 0.0);
  for (std::size_t k = 0; k < values.size(); ++k) dense[static_cast<std::size_t>(rows[k] * 3 + cols[k])] = values[k];

  {
    std::vector<double> labels(160);
    for (std::size_t i = 0; i < 160; ++i) labels[i] = dense[i * 3] > 0.0 ? 1.0 : 0.0;
    batch.y = pluss::make_series(labels, {160}, f64);
  }
  const auto triplet = sparse::make_triplet(160, 3, rows, cols, values);
  const auto csr = sparse::to_csr(triplet);
  sparse::BinaryLinearModel from_triplet{}, from_csr{};
  from_triplet.learn_(triplet, batch.y);
  from_csr.learn_(csr, batch.y);
  check(flat(from_triplet.infer_scores(triplet)) == flat(from_csr.infer_scores(csr)), "a triplet and its CSR train and score identically");
  check(flat(from_triplet.infer(csr)) == flat(from_triplet.infer(triplet)), "and predict identically");

  lymph::LabeledBatch dense_batch{};
  dense_batch.features.x = pluss::make_series(dense, {160, 3}, f64);
  dense_batch.y = batch.y;
  auto est = cls::make_classifier(lymph::models::logistic_regression().model_spec().value()).move_value();
  check(est->learn(cls::LabeledBatch{{dense_batch.features.x}, dense_batch.y}).ok(), "dense classic fits the same matrix");
  const auto sp = flat(from_triplet.infer(triplet));
  const auto dp = flat(est->infer(cls::FeatureBatch{dense_batch.features.x}).value());
  double agree = 0;
  for (std::size_t i = 0; i < sp.size(); ++i) agree += sp[i] == dp[i];
  check(agree / static_cast<double>(sp.size()) > 0.97, "sparse and dense linear models agree on the rows (within solver differences)");
  const auto truth = flat(batch.y);
  double right = 0;
  for (std::size_t i = 0; i < sp.size(); ++i) right += sp[i] == truth[i];
  check(right / 160.0 > 0.9, "the sparse model learned the rule");
  // assess_series is the metric of its own predictions.
  const auto acc = flat(from_triplet.assess_series(triplet, batch.y, {.metrics = {lymph::MetricKind::Accuracy}}))[0];
  check(std::fabs(acc - right / 160.0) < 1e-12, "sparse assess accuracy is the accuracy of its predictions");
  // Bad triplets are refused.
  try {
    (void)sparse::make_triplet(2, 2, {0, 5}, {0, 1}, {1.0, 2.0});
    check(false, "an index outside the matrix is refused");
  } catch (const pluss::Error&) {
  }
}

// The confidence of each row's top class: probabilities as given, margins through a sigmoid (binary) or softmax.
static std::vector<double> hand_confidence(const std::vector<double>& scores, std::size_t rows) {
  const std::size_t per = scores.size() / rows;
  std::vector<double> out(rows);
  if (per == 1) {
    const bool probability = *std::min_element(scores.begin(), scores.end()) >= 0.0 && *std::max_element(scores.begin(), scores.end()) <= 1.0;
    for (std::size_t k = 0; k < rows; ++k) {
      const double p = probability ? scores[k] : 1.0 / (1.0 + std::exp(-scores[k]));
      out[k] = std::max(p, 1.0 - p);
    }
    return out;
  }
  bool stochastic = *std::min_element(scores.begin(), scores.end()) >= 0.0 && *std::max_element(scores.begin(), scores.end()) <= 1.0;
  for (std::size_t k = 0; stochastic && k < rows; ++k) {
    double sum = 0;
    for (std::size_t c = 0; c < per; ++c) sum += scores[k * per + c];
    stochastic = std::fabs(sum - 1.0) < 1e-6;
  }
  for (std::size_t k = 0; k < rows; ++k) {
    const double top = *std::max_element(scores.begin() + static_cast<std::ptrdiff_t>(k * per), scores.begin() + static_cast<std::ptrdiff_t>((k + 1) * per));
    if (stochastic) {
      out[k] = top;
    } else {
      double denom = 0;
      for (std::size_t c = 0; c < per; ++c) denom += std::exp(scores[k * per + c] - top);
      out[k] = 1.0 / denom;
    }
  }
  return out;
}

// Self-training by hand with classic: a classifier on the labeled rows, then the unlabeled rows it is sure about.
static std::vector<double> self_train_by_hand(const lymph::ModelSpec& spec, const lymph::LabeledBatch& batch, double confidence, std::int64_t max_rounds) {
  std::vector<double> labels = flat(batch.y);
  const std::int64_t n = static_cast<std::int64_t>(labels.size());
  const auto x = batch.features.x;
  for (std::int64_t round = 0; round < max_rounds; ++round) {
    std::vector<std::int64_t> known, unknown;
    for (std::int64_t i = 0; i < n; ++i) (labels[static_cast<std::size_t>(i)] != -1.0 ? known : unknown).push_back(i);
    if (unknown.empty()) break;
    auto est = cls::make_classifier(spec).move_value();
    std::vector<double> ky;
    for (auto i : known) ky.push_back(labels[static_cast<std::size_t>(i)]);
    const Series kx = x.index_select(0, pluss::make_series(known, {static_cast<std::int64_t>(known.size())}, pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU)));
    if (!est->learn(cls::LabeledBatch{{kx}, pluss::make_series(ky, {static_cast<std::int64_t>(ky.size())}, f64)}).ok()) break;
    const Series ux = x.index_select(0, pluss::make_series(unknown, {static_cast<std::int64_t>(unknown.size())}, pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU)));
    const auto predicted = flat(est->infer(cls::FeatureBatch{ux}).value());
    const auto scores = flat(est->infer_scores(cls::FeatureBatch{ux}).value());
    const std::vector<double> conf = hand_confidence(scores, unknown.size());
    bool any = false;
    for (std::size_t k = 0; k < unknown.size(); ++k) {
      if (conf[k] > confidence) {
        labels[static_cast<std::size_t>(unknown[k])] = predicted[k];
        any = true;
      }
    }
    if (!any) break;
  }
  return labels;
}

static void semi_matches_by_hand() {
  for (int classes : {2, 3}) {
    lymph::LabeledBatch batch = make_batch(150, classes, 17, 3.0);
    // Hide 70% of the labels.
    std::vector<double> y = flat(batch.y);
    for (std::size_t i = 0; i < y.size(); ++i)
      if (i % 10 >= 3) y[i] = -1.0;
    const lymph::LabeledBatch hidden{batch.features, pluss::make_series(y, {150}, f64)};
    const std::string tag = "classes " + std::to_string(classes);

    auto model = lymph::models::logistic_regression();
    const auto result = semi::model(model).run(hidden, {.confidence = 0.8, .max_rounds = 4});
    check(flat(hidden.y) == y, tag + ": the labels passed in are left as they were");
    const auto want = self_train_by_hand(model.model_spec().value(), hidden, 0.8, 4);
    const auto got = flat(result.labels());
    check(got == want, tag + ": pseudo-labels equal a by-hand self-training run");
    check(result.pseudo_labeled_count() > 0, tag + ": some rows were pseudo-labeled at confidence 0.8 on well-separated classes");
    // Rows labeled from the start keep their labels.
    bool kept = true;
    const auto truth = flat(batch.y);
    for (std::size_t i = 0; i < y.size(); ++i)
      if (y[i] != -1.0) kept = kept && got[i] == y[i];
    check(kept, tag + ": given labels are never changed");
    // Pseudo-labels on a well separated problem are mostly right.
    double right = 0, total = 0;
    for (std::size_t i = 0; i < y.size(); ++i)
      if (y[i] == -1.0 && got[i] != -1.0) {
        right += got[i] == truth[i];
        total += 1;
      }
    check(total == 0 || right / total > 0.8, tag + ": pseudo-labels agree with the hidden truth");

    // Top-k picks the k most confident rows each round.
    const auto topk = semi::model(model).run(hidden, {.select = semi::SelectKind::TopK, .top_k = 5, .max_rounds = 1});
    check(topk.pseudo_labeled_count() == 5, tag + ": top_k labels exactly k rows in a round");
    const auto topk_labels = flat(topk.labels());
    auto est = cls::make_classifier(model.model_spec().value()).move_value();
    std::vector<std::int64_t> known;
    std::vector<double> ky;
    for (std::size_t i = 0; i < y.size(); ++i)
      if (y[i] != -1.0) {
        known.push_back(static_cast<std::int64_t>(i));
        ky.push_back(y[i]);
      }
    const pluss::Config ints = pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU);
    check(est->learn(cls::LabeledBatch{{batch.features.x.index_select(0, pluss::make_series(known, {static_cast<std::int64_t>(known.size())}, ints))},
                                       pluss::make_series(ky, {static_cast<std::int64_t>(ky.size())}, f64)}).ok(), tag + ": classic fits the labeled rows");
    std::vector<std::int64_t> unknown;
    for (std::size_t i = 0; i < y.size(); ++i)
      if (y[i] == -1.0) unknown.push_back(static_cast<std::int64_t>(i));
    const auto scores = flat(est->infer_scores(cls::FeatureBatch{batch.features.x.index_select(0, pluss::make_series(unknown, {static_cast<std::int64_t>(unknown.size())}, ints))}).value());
    const std::vector<double> conf = hand_confidence(scores, unknown.size());
    std::vector<double> sorted = conf;
    std::sort(sorted.begin(), sorted.end(), std::greater<>());
    const double cutoff = sorted[4];
    bool most_confident = true;
    for (std::size_t k = 0; k < unknown.size(); ++k)
      if (topk_labels[static_cast<std::size_t>(unknown[k])] != -1.0) most_confident = most_confident && conf[k] >= cutoff - 1e-12;
    check(most_confident, tag + ": top_k labels the most confident rows");
  }
}

// The unsupervised runners' accessors against what the numbers must satisfy, and against classic's own transformer.
static void unsupervised_and_detect() {
  namespace cluster = pluss::ai::lymph::models::cluster;
  namespace embed = pluss::ai::lymph::models::embed;
  namespace detect = pluss::ai::lymph::models::detect;
  // Two blobs in three dimensions.
  lymph::FeatureBatch fb{};
  {
    const Series noise = pluss::series::randn({120, 3}, ScalarType::Float64, 5).to(pluss::pCPU, ScalarType::Float64) * 0.3;
    std::vector<double> shift(120 * 3, 0.0);
    for (std::size_t i = 60; i < 120; ++i) shift[i * 3] = 5.0, shift[i * 3 + 1] = -4.0;
    fb.x = noise + pluss::make_series(shift, {120, 3}, f64);
  }
  const auto x = flat(fb.x);

  // k-means: labels and centers are one fitted model; every center is the mean of its own rows.
  {
    const auto result = cluster::model(lymph::models::kmeans({.clusters = 2})).run(fb);
    auto est = cls::make_transformer(lymph::models::kmeans({.clusters = 2}).model_spec().value()).move_value();
    check(est->learn(cls::FeatureBatch{fb.x}).ok(), "classic fits kmeans");
    check(flat(result.labels()) == flat(est->map(cls::FeatureBatch{fb.x}).value()), "cluster labels equal classic's map of the same rows");
    const auto labels = flat(result.labels());
    const auto centers = flat(result.centers());
    check(centers.size() == 6 && result.cluster_count() == 2, "centers are [clusters, features]");
    bool means = true;
    for (int c = 0; c < 2; ++c) {
      std::vector<double> sum(3, 0.0);
      double count = 0;
      for (std::size_t i = 0; i < labels.size(); ++i)
        if (labels[i] == c) {
          count += 1;
          for (int j = 0; j < 3; ++j) sum[static_cast<std::size_t>(j)] += x[i * 3 + static_cast<std::size_t>(j)];
        }
      for (int j = 0; j < 3; ++j) means = means && count > 0 && std::fabs(centers[static_cast<std::size_t>(c * 3 + j)] - sum[static_cast<std::size_t>(j)] / count) < 1e-6;
    }
    check(means, "each center is the mean of the rows assigned to it");
  }

  // PCA: the mean is the column mean, components are orthonormal, variances fall and equal the variance of the scores.
  {
    const auto result = embed::model(lymph::models::pca({.components = 2})).run(fb);
    auto est = cls::make_transformer(lymph::models::pca({.components = 2}).model_spec().value()).move_value();
    check(est->learn(cls::FeatureBatch{fb.x}).ok(), "classic fits pca");
    check(flat(result.coordinates()) == flat(est->map(cls::FeatureBatch{fb.x}).value()), "embedding equals classic's map of the same rows");
    const auto mean = flat(result.mean());
    for (int j = 0; j < 3; ++j) {
      double m = 0;
      for (std::size_t i = 0; i < 120; ++i) m += x[i * 3 + static_cast<std::size_t>(j)];
      check(std::fabs(mean[static_cast<std::size_t>(j)] - m / 120.0) < 1e-9, "pca mean is the column mean " + std::to_string(j));
    }
    const auto comp = flat(result.components());  // read as [components, features] or [features, components]
    check(comp.size() == 6, "two components of three features");
    const auto var = flat(result.variances());
    const auto coord = flat(result.coordinates());
    check(var.size() >= 2 && var[0] >= var[1], "component variances fall");
    for (std::size_t k = 0; k < 2; ++k) {
      double m = 0, v = 0;
      for (std::size_t i = 0; i < 120; ++i) m += coord[i * 2 + k];
      m /= 120.0;
      for (std::size_t i = 0; i < 120; ++i) v += (coord[i * 2 + k] - m) * (coord[i * 2 + k] - m);
      const double ddof0 = v / 120.0, ddof1 = v / 119.0;
      check(std::fabs(var[k] - ddof0) < 1e-6 * std::max(1.0, ddof0) || std::fabs(var[k] - ddof1) < 1e-6 * std::max(1.0, ddof1),
            "variance " + std::to_string(k) + " is the variance of that coordinate");
    }
  }

  // Detectors: labels equal classic's, flagged rows are the -1 labels, and the rate is the share flagged.
  for (int which = 0; which < 2; ++which) {
    lymph::FeatureBatch outliers = fb;
    std::vector<double> data = x;
    data[0] = 40.0, data[1] = 40.0, data[2] = 40.0;  // one obvious outlier
    outliers.x = pluss::make_series(data, {120, 3}, f64);
    const auto model = which == 0 ? lymph::models::isolation_detector() : lymph::models::one_class_svm();
    const auto result = detect::model(model).run(outliers);
    auto est = cls::make_transformer(model.model_spec().value()).move_value();
    const auto learned = est->learn(cls::FeatureBatch{outliers.x});
    check(learned.ok(), "classic fits the detector");
    check(flat(result.labels()) == flat(est->map(cls::FeatureBatch{outliers.x}).value()), "detector labels equal classic's map of the same rows");
    const auto labels = flat(result.labels());
    double flagged = 0;
    for (double v : labels) flagged += v == -1.0 ? 1.0 : 0.0;
    check(static_cast<double>(result.flagged_count()) == flagged && std::fabs(result.flagged_rate() - flagged / 120.0) < 1e-12, "flagged count and rate follow the -1 labels");
    check(labels[0] == -1.0, "the planted outlier is flagged");
    if (!std::isfinite(result.threshold())) {
      std::cout << "which " << which << " threshold " << result.threshold() << " states:";
      for (const auto& group : result.model().dump_transform_states()) { std::cout << " ["; for (const auto& t : group) std::cout << (t.defined() ? std::to_string(t.numel()) : "undef") << ","; std::cout << "]"; }
      std::cout << "\n";
    }
    check(std::isfinite(result.threshold()), "the detector reports its threshold");
  }
}

int main() {
  online_matches_core();
  sparse_matches_dense();
  semi_matches_by_hand();
  unsupervised_and_detect();
  std::cout << (failures == 0 ? "lymph classic models: all checks passed" : "lymph classic models: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

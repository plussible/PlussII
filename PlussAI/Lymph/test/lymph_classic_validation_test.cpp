// Differential test: lymph's splits and cross-validation against a direct classic call and scikit-learn's conventions.
//
// Each fold lymph reports (its train and test row indices) is refitted by hand with classic and scored there; the
// per-fold metrics, their mean and their spread must agree bit for bit. The index sets themselves are checked against
// what scikit-learn's splitters promise: every row tested once, folds of sizes n // k plus one for the first n % k,
// unshuffled folds in row order, stratified folds keeping class proportions, and the same seed giving the same split.
// A target encoder inside the model is fitted per fold from the training rows only.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <set>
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

static std::vector<std::int64_t> ids(const Series& s) {
  std::vector<std::int64_t> out;
  for (double v : flat(s)) out.push_back(static_cast<std::int64_t>(v));
  return out;
}

static lymph::LabeledBatch make_batch(std::int64_t n, int classes, std::uint64_t seed) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::series::randn({n, 3}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  const Series s = b.features.x.select(1, 0) + b.features.x.select(1, 1) * 0.5;
  b.y = classes == 2 ? (s > 0.4).to(ScalarType::Float64)
                     : (s > 0.7).to(ScalarType::Float64) + (s > -0.3).to(ScalarType::Float64);
  return b;
}

// Folds from lymph's cross_validate, refitted by hand.
static void folds_match_classic() {
  for (int classes : {2, 3}) {
    const lymph::LabeledBatch batch = make_batch(97, classes, 5);
    for (auto make : {+[] { return lymph::models::logistic_regression(); }, +[] { return lymph::models::knn_classifier(); },
                      +[] { return lymph::models::decision_tree_classifier(); }}) {
      const lymph::models::Model model = make();
      const std::string tag = "classes=" + std::to_string(classes);
      lymph::selection::CrossValOptions cv{};
      cv.folds = 4;
      cv.random_state = 17;
      try {
        const auto report = lymph::metrics::detail::cross_validate(model.model_spec().value(), batch, cv);
        check(report.report.folds.size() == 4, tag + ": four folds");
        std::vector<double> per_fold;
        for (const auto& fold : report.report.folds) {
          const auto train = cls::slice_labeled_batch(batch, fold.train_indices).move_value();
          const auto test = cls::slice_labeled_batch(batch, fold.test_indices).move_value();
          auto est = cls::make_classifier(model.model_spec().value()).move_value();
          check(est->learn(train).ok(), tag + ": classic fits the fold");
          const double want = flat(est->assess(test).value())[0];
          const double got = flat(fold.metrics)[0];
          check(got == want, tag + ": fold accuracy equals classic exactly");
          per_fold.push_back(got);
        }
        const double mean = std::accumulate(per_fold.begin(), per_fold.end(), 0.0) / static_cast<double>(per_fold.size());
        double var = 0.0;
        for (double v : per_fold) var += (v - mean) * (v - mean);
        const double reported_mean = report.mean.accuracy.item<double>();
        const double reported_std = report.stdev.accuracy.item<double>();
        check(std::fabs(reported_mean - mean) < 1e-12, tag + ": mean over folds");
        // Population spread (divide by the number of folds), as numpy.std does by default.
        check(std::fabs(reported_std - std::sqrt(var / static_cast<double>(per_fold.size()))) < 1e-12,
              tag + ": spread over folds is the population standard deviation");
      } catch (const pluss::Error& e) {
        check(false, tag + ": raised " + std::string(e.message()));
      }
    }
  }
}

static void kfold_conventions() {
  const lymph::LabeledBatch batch = make_batch(52, 2, 9);
  const auto spec = lymph::models::logistic_regression().model_spec().value();

  // Unshuffled, unstratified: contiguous test blocks, first n % k folds one row larger.
  {
    lymph::selection::CrossValOptions cv{};
    cv.folds = 5;
    cv.shuffle = false;
    cv.reliability_defaults = false;
    const auto report = lymph::metrics::detail::cross_validate(spec, batch, cv);
    const std::vector<std::int64_t> want_sizes = {11, 11, 10, 10, 10};
    std::int64_t start = 0;
    for (std::size_t f = 0; f < 5; ++f) {
      const auto test = ids(report.report.folds[f].test_indices);
      check(static_cast<std::int64_t>(test.size()) == want_sizes[f], "KFold size of fold " + std::to_string(f));
      bool contiguous = true;
      for (std::size_t i = 0; i < test.size(); ++i) contiguous = contiguous && test[i] == start + static_cast<std::int64_t>(i);
      check(contiguous, "KFold(shuffle=False) fold " + std::to_string(f) + " is the next block of rows");
      start += want_sizes[f];
      const auto train = ids(report.report.folds[f].train_indices);
      check(static_cast<std::int64_t>(train.size()) + want_sizes[f] == 52, "train + test is every row, fold " + std::to_string(f));
      std::set<std::int64_t> tr(train.begin(), train.end());
      bool disjoint = true;
      for (auto t : test) disjoint = disjoint && !tr.contains(t);
      check(disjoint, "train and test are disjoint, fold " + std::to_string(f));
    }
  }

  // Shuffled: every row is tested exactly once, the same seed repeats, another seed differs.
  {
    auto folds_of = [&](std::uint64_t seed) {
      lymph::selection::CrossValOptions cv{};
      cv.folds = 5;
      cv.random_state = seed;
      cv.reliability_defaults = false;
      std::vector<std::vector<std::int64_t>> out;
      for (const auto& f : lymph::metrics::detail::cross_validate(spec, batch, cv).report.folds) out.push_back(ids(f.test_indices));
      return out;
    };
    const auto a = folds_of(3);
    const auto b = folds_of(3);
    const auto c = folds_of(4);
    check(a == b, "the same random_state gives the same folds");
    check(a != c, "another random_state gives other folds");
    std::vector<std::int64_t> seen;
    for (const auto& f : a) seen.insert(seen.end(), f.begin(), f.end());
    std::sort(seen.begin(), seen.end());
    std::vector<std::int64_t> all(52);
    std::iota(all.begin(), all.end(), 0);
    check(seen == all, "every row is tested exactly once");
  }

  // Stratified: each fold keeps the class balance within one row.
  {
    lymph::selection::CrossValOptions cv{};
    cv.folds = 4;
    cv.stratified = true;
    cv.random_state = 2;
    const auto labels = flat(batch.y);
    double positives = 0;
    for (double v : labels) positives += v;
    const auto report = lymph::metrics::detail::cross_validate(spec, batch, cv);
    for (const auto& fold : report.report.folds) {
      const auto test = ids(fold.test_indices);
      double p = 0;
      for (auto i : test) p += labels[static_cast<std::size_t>(i)];
      const double expect = positives * static_cast<double>(test.size()) / 52.0;
      check(std::fabs(p - expect) <= 1.0, "stratified fold keeps the class balance");
    }
  }
}

static void holdout_conventions() {
  const lymph::LabeledBatch batch = make_batch(50, 2, 4);
  // sizes: test = ceil(test_size * n), train = n - test (scikit-learn's train_test_split).
  for (double frac : {0.2, 0.25, 0.33}) {
    lymph::prep::HoldoutSplitOptions o{};
    o.test_size = frac;
    o.random_state = 8;
    const auto split = lymph::prep::holdout_split(batch, o);
    const auto want_test = static_cast<std::int64_t>(std::ceil(frac * 50.0));
    check(split.test_batch.features.sample_count() == want_test,
          "holdout test size for test_size " + std::to_string(frac) + ": " +
              std::to_string(split.test_batch.features.sample_count()) + " rows, scikit-learn " + std::to_string(want_test));
    check(split.train_batch.features.sample_count() + split.test_batch.features.sample_count() == 50, "holdout covers every row");
  }
  // shuffle=False takes the last rows as the test set.
  {
    lymph::prep::HoldoutSplitOptions o{};
    o.shuffle = false;
    const auto split = lymph::prep::holdout_split(batch, o);
    const auto test = ids(split.indices.test_indices);
    bool tail = !test.empty();
    for (std::size_t i = 0; i < test.size(); ++i) tail = tail && test[i] == 50 - static_cast<std::int64_t>(test.size()) + static_cast<std::int64_t>(i);
    check(tail, "holdout with shuffle=false tests the last rows");
  }
  // The rows of both sides are the rows the indices name.
  {
    lymph::prep::HoldoutSplitOptions o{};
    o.random_state = 6;
    const auto split = lymph::prep::holdout_split(batch, o);
    const auto tr = ids(split.indices.train_indices);
    const auto x = flat(batch.features.x);
    const auto got = flat(split.train_batch.features.x);
    bool rows = got.size() == tr.size() * 3;
    for (std::size_t i = 0; rows && i < tr.size(); ++i)
      for (std::size_t j = 0; j < 3; ++j) rows = rows && got[i * 3 + j] == x[static_cast<std::size_t>(tr[i]) * 3 + j];
    check(rows, "holdout train rows are the indexed rows");
    lymph::prep::HoldoutSplitOptions o2 = o;
    check(ids(lymph::prep::holdout_split(batch, o2).indices.test_indices) == ids(split.indices.test_indices), "same seed, same holdout");
    o2.random_state = 7;
    check(ids(lymph::prep::holdout_split(batch, o2).indices.test_indices) != ids(split.indices.test_indices), "another seed, another holdout");
  }
  // Stratified holdout keeps the class share.
  {
    lymph::prep::HoldoutSplitOptions o{};
    o.stratify = batch.y;
    o.random_state = 1;
    const auto split = lymph::prep::holdout_split(batch, o);
    const auto labels = flat(batch.y);
    double all_p = 0, test_p = 0;
    for (double v : labels) all_p += v;
    const auto test = ids(split.indices.test_indices);
    for (auto i : test) test_p += labels[static_cast<std::size_t>(i)];
    check(std::fabs(test_p - all_p * static_cast<double>(test.size()) / 50.0) <= 1.0, "stratified holdout keeps the class share");
  }
}

// A target encoder inside the model sees only each fold's training rows.
static void encoder_inside_folds() {
  const std::int64_t n = 60;
  std::vector<double> cat(static_cast<std::size_t>(n)), y(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    cat[static_cast<std::size_t>(i)] = static_cast<double>((i * 5) % 4);
    y[static_cast<std::size_t>(i)] = (i % 3 == 0) ? 1.0 : 0.0;
  }
  lymph::LabeledBatch batch{};
  batch.features.x = pluss::make_series(cat, {n, 1}, f64);
  batch.y = pluss::make_series(y, {n}, f64);

  const auto spec = lymph::models::decision_tree_classifier().model_spec().value();
  lymph::selection::CrossValOptions cv{};
  cv.folds = 3;
  cv.random_state = 1;
  lymph::TrainOptions train{};
  // The by-hand run: encode with the fold's training rows only, then fit and score.
  auto flow_for = [&] {
    auto flow = cls::make_flow(spec).move_value();
    (void)flow.add_target_encoder(lymph::prep::TargetEncoderOptions{});
    return flow;
  };
  // Through a lymph Model with the stage attached, one fold at a time, using lymph's own fold indices.
  const auto folds = lymph::metrics::detail::cross_validate(spec, batch, cv, train).report.folds;
  for (std::size_t f = 0; f < folds.size(); ++f) {
    const auto tr = cls::slice_labeled_batch(batch, folds[f].train_indices).move_value();
    const auto te = cls::slice_labeled_batch(batch, folds[f].test_indices).move_value();
    auto flow = flow_for();
    check(flow.learn(tr).ok(), "classic fits the encoded fold");
    const double want = flat(flow.assess(te).value())[0];

    lymph::models::Model m = lymph::models::decision_tree_classifier();
    (void)m.workflow().add_target_encoder(lymph::prep::TargetEncoderOptions{});
    m.learn_(tr);
    const double got = flat(m.assess_series(te))[0];
    check(got == want, "fold " + std::to_string(f) + ": a target encoder in a lymph model scores as classic does");
  }
}

int main() {
  folds_match_classic();
  kfold_conventions();
  holdout_conventions();
  encoder_inside_folds();
  std::cout << (failures == 0 ? "lymph classic validation: all checks passed" : "lymph classic validation: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

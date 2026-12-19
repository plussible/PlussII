// Time-series, grouped, repeated and stratified splits against the rules scikit-learn's splitters state.
//
// TimeSeriesSplit(n_splits=k, test_size, gap, max_train_size): test windows are consecutive blocks ending at the last
// row, the train window ends `gap` rows before its test window starts and starts at row 0 (or max_train_size rows
// back). GroupKFold: a group is never split across folds, every row is tested once, fold sizes stay balanced.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace sel = pluss::ai::lymph::selection;
using pluss::ScalarType;
using pluss::Series;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

static std::vector<std::int64_t> ids(const Series& s) {
  std::vector<std::int64_t> out;
  for (double v : s.to(pluss::pCPU, ScalarType::Float64).reshape({-1}).contiguous().items<double>()) out.push_back(static_cast<std::int64_t>(v));
  return out;
}

static std::vector<std::int64_t> range(std::int64_t a, std::int64_t b) {
  std::vector<std::int64_t> out;
  for (std::int64_t i = a; i < b; ++i) out.push_back(i);
  return out;
}

static lymph::LabeledBatch make_batch(std::int64_t n, int classes, std::uint64_t seed) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::series::randn({n, 2}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  const Series s = b.features.x.select(1, 0);
  b.y = classes == 2 ? (s > 0.0).to(ScalarType::Float64) : (s > 0.5).to(ScalarType::Float64) + (s > -0.5).to(ScalarType::Float64);
  return b;
}

// Expected window of one scikit-learn TimeSeriesSplit fold.
struct Window {
  std::int64_t train_start, train_end, test_start, test_end;
};

static std::vector<Window> sklearn_windows(std::int64_t n, std::int64_t k, std::int64_t test_size, std::int64_t gap, std::int64_t max_train) {
  if (test_size <= 0) test_size = n / (k + 1);
  std::vector<Window> out;
  for (std::int64_t start = n - k * test_size; start < n; start += test_size) {
    const std::int64_t train_end = start - gap;
    const std::int64_t train_start = max_train > 0 ? std::max<std::int64_t>(0, train_end - max_train) : 0;
    out.push_back({train_start, train_end, start, start + test_size});
  }
  return out;
}

static void time_series() {
  const std::int64_t n = 103;
  const lymph::LabeledBatch batch = make_batch(n, 2, 6);
  struct Case {
    std::int64_t folds, test_size, gap, max_train;
  };
  for (const Case& c : {Case{4, 0, 0, 0}, Case{5, 10, 0, 0}, Case{3, 12, 4, 0}, Case{4, 9, 2, 30}, Case{2, 0, 0, 0}}) {
    const std::string tag = "folds " + std::to_string(c.folds) + " test " + std::to_string(c.test_size) + " gap " + std::to_string(c.gap) + " max " + std::to_string(c.max_train);
    const auto want = sklearn_windows(n, c.folds, c.test_size, c.gap, c.max_train);

    lymph::prep::TimeSeriesSplitOptions o{};
    o.folds = c.folds;
    o.test_size = c.test_size;
    o.gap = c.gap;
    o.max_train_size = c.max_train;
    const auto splits = lymph::prep::timeseries_split(batch, o);
    check(splits.size() == want.size(), tag + ": number of folds");
    for (std::size_t f = 0; f < std::min(splits.size(), want.size()); ++f) {
      check(ids(splits[f].indices.train_indices) == range(want[f].train_start, want[f].train_end), tag + ": train window of fold " + std::to_string(f));
      check(ids(splits[f].indices.test_indices) == range(want[f].test_start, want[f].test_end), tag + ": test window of fold " + std::to_string(f));
      check(splits[f].test_batch.features.sample_count() == want[f].test_end - want[f].test_start, tag + ": test batch rows");
    }

    // The same windows drive cross-validation.
    sel::CrossValOptions cv{};
    cv.plan = lymph::CVPlanKind::TSCrossVal;
    cv.shuffle = false;  // a chronological plan refuses shuffling
    cv.folds = c.folds;
    cv.time_test_size = c.test_size;
    cv.time_gap = c.gap;
    cv.time_max_train_size = c.max_train;
    const auto report = lymph::metrics::detail::cross_validate(lymph::models::logistic_regression().model_spec().value(), batch, cv);
    check(report.report.folds.size() == want.size(), tag + ": cross-validation fold count");
    for (std::size_t f = 0; f < std::min(report.report.folds.size(), want.size()); ++f) {
      check(ids(report.report.folds[f].test_indices) == range(want[f].test_start, want[f].test_end), tag + ": cross-validation test window " + std::to_string(f));
      check(ids(report.report.folds[f].train_indices) == range(want[f].train_start, want[f].train_end), tag + ": cross-validation train window " + std::to_string(f));
    }
  }
  try {
    lymph::prep::TimeSeriesSplitOptions o{};
    o.folds = 200;
    (void)lymph::prep::timeseries_split(batch, o);
    check(false, "more folds than rows allow is refused");
  } catch (const pluss::Error&) {
  }

  // A frame whose time column is out of order: the folds follow time, and the indices name the frame's own rows.
  {
    const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
    const std::vector<double> value = {40, 10, 80, 20, 60, 30, 70, 50};
    const pluss::table::DataFrame frame({{"stamp", pluss::table::Shelf(pluss::make_timeline({
                                              "2024-01-04T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-08T00:00:00Z", "2024-01-02T00:00:00Z",
                                              "2024-01-06T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-07T00:00:00Z", "2024-01-05T00:00:00Z"}))},
                                         {"value", pluss::table::Shelf(pluss::make_series(value, {8}, f64))}});
    lymph::prep::TimeSeriesSplitOptions o{};
    o.folds = 2;
    o.test_size = 2;
    const auto splits = lymph::prep::timeseries_split(frame, "stamp", o);
    check(splits.size() == 2, "two chronological folds");
    // Value order by time is 10 20 30 40 50 60 70 80; the last test block is 70, 80.
    const auto last_test = ids(splits.back().indices.test_indices);
    std::vector<double> named;
    for (auto i : last_test) named.push_back(value[static_cast<std::size_t>(i)]);
    std::sort(named.begin(), named.end());
    check(named == std::vector<double>({70.0, 80.0}), "the test indices of the last fold name the rows of the frame as given (values 70 and 80)");
    const auto train_last = ids(splits.back().indices.train_indices);
    bool earlier = true;
    for (auto i : train_last) earlier = earlier && value[static_cast<std::size_t>(i)] < 70.0;
    check(earlier, "the train indices name rows earlier in time than the test rows");
  }
}

static void groups_and_repeats() {
  const std::int64_t n = 100;
  const lymph::LabeledBatch batch = make_batch(n, 2, 14);
  // 9 groups of unequal size.
  std::vector<double> g(static_cast<std::size_t>(n));
  const std::vector<std::int64_t> sizes = {20, 17, 15, 12, 10, 9, 7, 6, 4};
  std::size_t at = 0;
  for (std::size_t k = 0; k < sizes.size(); ++k)
    for (std::int64_t i = 0; i < sizes[k]; ++i) g[at++] = static_cast<double>(k);
  const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);

  sel::CrossValOptions cv{};
  cv.plan = lymph::CVPlanKind::GroupCrossVal;
  cv.folds = 3;
  cv.groups = pluss::make_series(g, {n}, f64);
  cv.random_state = 3;
  const auto report = lymph::metrics::detail::cross_validate(lymph::models::logistic_regression().model_spec().value(), batch, cv);
  check(report.report.folds.size() == 3, "group folds count");
  std::map<std::int64_t, std::set<std::size_t>> fold_of_group;
  std::vector<std::int64_t> tested;
  std::size_t smallest = 1000, largest = 0;
  for (std::size_t f = 0; f < report.report.folds.size(); ++f) {
    const auto test = ids(report.report.folds[f].test_indices);
    const auto train = ids(report.report.folds[f].train_indices);
    smallest = std::min(smallest, test.size());
    largest = std::max(largest, test.size());
    for (auto i : test) {
      fold_of_group[static_cast<std::int64_t>(g[static_cast<std::size_t>(i)])].insert(f);
      tested.push_back(i);
    }
    std::set<std::int64_t> test_groups;
    for (auto i : test) test_groups.insert(static_cast<std::int64_t>(g[static_cast<std::size_t>(i)]));
    bool leak = false;
    for (auto i : train) leak = leak || test_groups.contains(static_cast<std::int64_t>(g[static_cast<std::size_t>(i)]));
    check(!leak, "no group is in both the train and test side of fold " + std::to_string(f));
  }
  bool whole = true;
  for (const auto& [group, folds] : fold_of_group) whole = whole && folds.size() == 1;
  check(whole, "a group is never split across test folds");
  std::sort(tested.begin(), tested.end());
  check(tested == range(0, n), "every row is tested once");
  check(largest - smallest <= 20, "group fold sizes stay balanced to within the largest group");

  // Group folds without groups, or with the wrong length, are refused.
  sel::CrossValOptions bad = cv;
  bad.groups = pluss::series::undefined();
  try {
    (void)lymph::metrics::detail::cross_validate(lymph::models::logistic_regression().model_spec().value(), batch, bad);
    check(false, "group folds need groups");
  } catch (const pluss::Error&) {
  }

  // Repeated folds: every repeat covers every row once, repeats differ.
  sel::CrossValOptions rep{};
  rep.folds = 4;
  rep.repeats = 3;
  rep.random_state = 2;
  const auto rr = lymph::metrics::detail::cross_validate(lymph::models::logistic_regression().model_spec().value(), batch, rep);
  check(rr.report.folds.size() == 12, "folds times repeats");
  std::vector<std::vector<std::int64_t>> per_repeat(3);
  for (std::size_t f = 0; f < rr.report.folds.size() && f < 12; ++f) {
    const auto t = ids(rr.report.folds[f].test_indices);
    per_repeat[f / 4].insert(per_repeat[f / 4].end(), t.begin(), t.end());
  }
  for (auto& r : per_repeat) std::sort(r.begin(), r.end());
  check(per_repeat[0] == range(0, n) && per_repeat[1] == range(0, n) && per_repeat[2] == range(0, n), "each repeat tests every row once");
  check(ids(rr.report.folds[0].test_indices) != ids(rr.report.folds[4].test_indices), "repeats shuffle differently");

  // Stratified, three classes: each fold's class counts sit within one row of the class share.
  const lymph::LabeledBatch mb = make_batch(150, 3, 5);
  sel::CrossValOptions st{};
  st.folds = 5;
  st.stratified = true;
  st.random_state = 1;
  const auto sr = lymph::metrics::detail::cross_validate(lymph::models::logistic_regression().model_spec().value(), mb, st);
  const auto y = ids(mb.y);
  std::vector<double> total(3, 0.0);
  for (auto v : y) total[static_cast<std::size_t>(v)] += 1.0;
  bool balanced = true;
  for (const auto& fold : sr.report.folds) {
    const auto t = ids(fold.test_indices);
    std::vector<double> got(3, 0.0);
    for (auto i : t) got[static_cast<std::size_t>(y[static_cast<std::size_t>(i)])] += 1.0;
    for (int c = 0; c < 3; ++c) balanced = balanced && std::fabs(got[static_cast<std::size_t>(c)] - total[static_cast<std::size_t>(c)] * static_cast<double>(t.size()) / 150.0) <= 1.0;
  }
  check(balanced, "stratified folds keep each class's share within one row");
}

int main() {
  time_series();
  groups_and_repeats();
  std::cout << (failures == 0 ? "lymph classic splits: all checks passed" : "lymph classic splits: failed") << '\n';
  return failures == 0 ? 0 : 1;
}

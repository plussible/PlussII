#include "pluss/subsp/stats/classification.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

namespace pluss::subsp::stats::classification {
namespace {

using pluss::ScalarType;
using pluss::Series;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// A probability of exactly 0 or 1 that is wrong would make the log loss infinite; it is held this far inside the interval.
constexpr double kProbabilityFloor = 1e-15;
// The probabilities of one row of a multi-class model must add up to 1 within this distance.
constexpr double kRowSumTolerance = 1e-6;

std::vector<double> host_(const Series& s, const char* op, const char* what) {
  PLUSS_CHECK(s.dim() == 1, std::string(op) + ": " + what + " must be a rank-one Series");
  return s.to(pluss::pCPU, ScalarType::Float64).host<double>();
}

double ratio_(double numerator, double denominator) { return denominator > 0.0 ? numerator / denominator : kNaN; }

struct Roc {
  std::vector<double> thresholds, fpr, tpr;
  double auc = kNaN, ks = kNaN;
};

// The ROC curve of 0/1 outcomes `y` scored by `p`: walk the rows from the highest score down, taking every row that shares a score together.
Roc roc_(const std::vector<double>& y, const std::vector<double>& p) {
  std::vector<std::int64_t> order(y.size());
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](std::int64_t a, std::int64_t b) { return p[a] > p[b]; });
  double positives = 0.0, negatives = 0.0;
  for (const double v : y) (v == 1.0 ? positives : negatives) += 1.0;
  Roc out;
  out.thresholds = {std::numeric_limits<double>::infinity()};
  out.fpr = {0.0};
  out.tpr = {0.0};
  double cum_tp = 0.0, cum_fp = 0.0, area = 0.0;
  for (std::size_t at = 0; at < order.size();) {
    const double value = p[order[at]];
    double step_tp = 0.0, step_fp = 0.0;
    for (; at < order.size() && p[order[at]] == value; ++at) (y[order[at]] == 1.0 ? step_tp : step_fp) += 1.0;
    // The trapezoid under the step; a tie between a positive and a negative is half a win.
    area += step_fp * (2.0 * cum_tp + step_tp) / 2.0;
    cum_tp += step_tp;
    cum_fp += step_fp;
    out.thresholds.push_back(value);
    out.fpr.push_back(negatives > 0.0 ? cum_fp / negatives : kNaN);
    out.tpr.push_back(positives > 0.0 ? cum_tp / positives : kNaN);
  }
  if (positives > 0.0 && negatives > 0.0) {
    out.auc = area / (positives * negatives);
    double ks = 0.0;
    for (std::size_t i = 0; i < out.fpr.size(); ++i) ks = std::max(ks, std::abs(out.tpr[i] - out.fpr[i]));
    out.ks = ks;
  }
  return out;
}

}  // namespace

BinaryScore binary_score(const Series& truth, const Series& probability, const ScoreOptions& options) {
  const char* op = "subsp::stats::classification::binary_score";
  PLUSS_CHECK(std::isfinite(options.threshold) && options.threshold >= 0.0 && options.threshold <= 1.0,
              std::string(op) + ": threshold must be between 0 and 1");
  const auto y_all = host_(truth, op, "truth");
  const auto p_all = host_(probability, op, "probability");
  PLUSS_CHECK(y_all.size() == p_all.size(), std::string(op) + ": truth and probability must have the same length");

  BinaryScore out;
  out.threshold = options.threshold;
  std::vector<double> y, p;
  y.reserve(y_all.size());
  p.reserve(p_all.size());
  for (std::size_t i = 0; i < y_all.size(); ++i) {
    if (std::isnan(y_all[i]) || std::isnan(p_all[i])) {
      PLUSS_CHECK(options.drop_missing, std::string(op) + ": row " + std::to_string(i) + " has a missing value");
      ++out.dropped_observations;
      continue;
    }
    PLUSS_CHECK(y_all[i] == 0.0 || y_all[i] == 1.0, std::string(op) + ": truth must be 0 or 1");
    PLUSS_CHECK(p_all[i] >= 0.0 && p_all[i] <= 1.0, std::string(op) + ": probability must be between 0 and 1");
    y.push_back(y_all[i]);
    p.push_back(p_all[i]);
  }
  const auto n = static_cast<std::int64_t>(y.size());
  PLUSS_CHECK(n > 0, std::string(op) + ": no complete rows to score");
  out.nobs = n;

  double loss = 0.0, squared = 0.0;
  for (std::int64_t i = 0; i < n; ++i) {
    const bool actual = y[i] == 1.0, predicted = p[i] >= options.threshold;
    (actual ? out.positives : out.negatives) += 1;
    if (actual && predicted) ++out.true_positives;
    else if (!actual && predicted) ++out.false_positives;
    else if (!actual) ++out.true_negatives;
    else ++out.false_negatives;
    const double clamped = std::min(1.0 - kProbabilityFloor, std::max(kProbabilityFloor, p[i]));
    loss -= actual ? std::log(clamped) : std::log(1.0 - clamped);
    squared += (p[i] - y[i]) * (p[i] - y[i]);
  }
  const double tp = static_cast<double>(out.true_positives), fp = static_cast<double>(out.false_positives),
               tn = static_cast<double>(out.true_negatives), fn = static_cast<double>(out.false_negatives);
  out.accuracy = (tp + tn) / static_cast<double>(n);
  out.precision = ratio_(tp, tp + fp);
  out.recall = ratio_(tp, tp + fn);
  out.specificity = ratio_(tn, tn + fp);
  out.f1 = ratio_(2.0 * tp, 2.0 * tp + fp + fn);
  out.balanced_accuracy = 0.5 * (out.recall + out.specificity);
  out.log_loss = loss / static_cast<double>(n);
  out.brier = squared / static_cast<double>(n);

  const auto curve = roc_(y, p);
  out.auc = curve.auc;
  out.ks = curve.ks;
  const auto& thresholds = curve.thresholds;
  const auto& fpr = curve.fpr;
  const auto& tpr = curve.tpr;

  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const auto count = static_cast<std::int64_t>(thresholds.size());
  out.roc_thresholds = pluss::make_series(thresholds, {count}, cfg);
  out.roc_fpr = pluss::make_series(fpr, {count}, cfg);
  out.roc_tpr = pluss::make_series(tpr, {count}, cfg);
  return out;
}

Series classify(const Series& probability, double threshold) {
  const char* op = "subsp::stats::classification::classify";
  PLUSS_CHECK(std::isfinite(threshold) && threshold >= 0.0 && threshold <= 1.0, std::string(op) + ": threshold must be between 0 and 1");
  auto values = host_(probability, op, "probability");
  for (auto& v : values) {
    if (std::isnan(v)) continue;
    PLUSS_CHECK(v >= 0.0 && v <= 1.0, std::string(op) + ": probability must be between 0 and 1");
    v = v >= threshold ? 1.0 : 0.0;
  }
  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  return pluss::make_series(values, {static_cast<std::int64_t>(values.size())}, cfg);
}

namespace {

// A [rows, classes] Series as host values, row by row.
std::vector<double> host_matrix_(const Series& s, const char* op, const char* what, std::int64_t& rows, std::int64_t& cols) {
  PLUSS_CHECK(s.dim() == 2, std::string(op) + ": " + what + " must be a [rows, classes] Series");
  rows = s.size(0);
  cols = s.size(1);
  return s.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
}

Series vector_series_(const std::vector<double>& values) {
  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  return pluss::make_series(values, {static_cast<std::int64_t>(values.size())}, cfg);
}

// The class with the largest probability; the lowest index wins a tie.
std::int64_t argmax_(const double* row, std::int64_t classes) {
  std::int64_t best = 0;
  for (std::int64_t k = 1; k < classes; ++k)
    if (row[k] > row[best]) best = k;
  return best;
}

}  // namespace

MulticlassScore multiclass_score(const Series& truth, const Series& probability, const MulticlassOptions& options) {
  const char* op = "subsp::stats::classification::multiclass_score";
  const auto y_all = host_(truth, op, "truth");
  std::int64_t rows = 0, classes = 0;
  const auto p_all = host_matrix_(probability, op, "probability", rows, classes);
  PLUSS_CHECK(static_cast<std::int64_t>(y_all.size()) == rows, std::string(op) + ": truth and probability must have the same number of rows");
  PLUSS_CHECK(classes >= 2, std::string(op) + ": probability needs at least two classes");

  MulticlassScore out;
  out.classes = classes;
  std::vector<std::int64_t> y;
  std::vector<double> p;
  for (std::int64_t i = 0; i < rows; ++i) {
    const double* row = p_all.data() + i * classes;
    bool missing = std::isnan(y_all[static_cast<std::size_t>(i)]);
    for (std::int64_t k = 0; k < classes; ++k) missing = missing || std::isnan(row[k]);
    if (missing) {
      PLUSS_CHECK(options.drop_missing, std::string(op) + ": row " + std::to_string(i) + " has a missing value");
      ++out.dropped_observations;
      continue;
    }
    const double label = y_all[static_cast<std::size_t>(i)];
    PLUSS_CHECK(label >= 0.0 && label < static_cast<double>(classes) && label == std::floor(label),
                std::string(op) + ": truth must be a class number from 0 to " + std::to_string(classes - 1));
    double sum = 0.0;
    for (std::int64_t k = 0; k < classes; ++k) {
      PLUSS_CHECK(row[k] >= 0.0 && row[k] <= 1.0, std::string(op) + ": probability must be between 0 and 1");
      sum += row[k];
    }
    PLUSS_CHECK(std::abs(sum - 1.0) <= kRowSumTolerance, std::string(op) + ": the probabilities of a row must add up to 1");
    y.push_back(static_cast<std::int64_t>(label));
    p.insert(p.end(), row, row + classes);
  }
  const auto n = static_cast<std::int64_t>(y.size());
  PLUSS_CHECK(n > 0, std::string(op) + ": no complete rows to score");
  out.nobs = n;

  const auto k_count = static_cast<std::size_t>(classes);
  std::vector<double> confusion(k_count * k_count, 0.0), support(k_count, 0.0), predicted_count(k_count, 0.0);
  double loss = 0.0, squared = 0.0, correct = 0.0;
  for (std::int64_t i = 0; i < n; ++i) {
    const double* row = p.data() + i * classes;
    const auto actual = static_cast<std::size_t>(y[static_cast<std::size_t>(i)]);
    const auto predicted = static_cast<std::size_t>(argmax_(row, classes));
    confusion[actual * k_count + predicted] += 1.0;
    support[actual] += 1.0;
    predicted_count[predicted] += 1.0;
    if (actual == predicted) correct += 1.0;
    loss -= std::log(std::min(1.0 - kProbabilityFloor, std::max(kProbabilityFloor, row[actual])));
    for (std::size_t k = 0; k < k_count; ++k) {
      const double miss = row[k] - (k == actual ? 1.0 : 0.0);
      squared += miss * miss;
    }
  }
  const double total = static_cast<double>(n);
  std::vector<double> precision(k_count), recall(k_count), f1(k_count), auc(k_count, kNaN);
  double macro_p = 0.0, macro_r = 0.0, macro_f = 0.0, weighted_p = 0.0, weighted_r = 0.0, weighted_f = 0.0;
  std::size_t counted_p = 0, counted_r = 0, counted_f = 0, counted_auc = 0;
  double auc_sum = 0.0;
  for (std::size_t k = 0; k < k_count; ++k) {
    const double hit = confusion[k * k_count + k];
    precision[k] = ratio_(hit, predicted_count[k]);
    recall[k] = ratio_(hit, support[k]);
    f1[k] = ratio_(2.0 * hit, predicted_count[k] + support[k]);
    // The average over classes skips a class for which the ratio is undefined; the weighted one weights by the rows of the class.
    if (std::isfinite(precision[k])) { macro_p += precision[k]; ++counted_p; weighted_p += precision[k] * support[k]; }
    if (std::isfinite(recall[k])) { macro_r += recall[k]; ++counted_r; weighted_r += recall[k] * support[k]; }
    if (std::isfinite(f1[k])) { macro_f += f1[k]; ++counted_f; weighted_f += f1[k] * support[k]; }
    // One against the rest: the class is the positive outcome, every other class the negative one.
    std::vector<double> is_class(static_cast<std::size_t>(n)), score(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
      is_class[static_cast<std::size_t>(i)] = y[static_cast<std::size_t>(i)] == static_cast<std::int64_t>(k) ? 1.0 : 0.0;
      score[static_cast<std::size_t>(i)] = p[static_cast<std::size_t>(i) * k_count + k];
    }
    auc[k] = roc_(is_class, score).auc;
    if (std::isfinite(auc[k])) { auc_sum += auc[k]; ++counted_auc; }
  }
  out.accuracy = correct / total;
  out.macro_precision = counted_p ? macro_p / static_cast<double>(counted_p) : kNaN;
  out.macro_recall = counted_r ? macro_r / static_cast<double>(counted_r) : kNaN;
  out.macro_f1 = counted_f ? macro_f / static_cast<double>(counted_f) : kNaN;
  out.weighted_precision = weighted_p / total;
  out.weighted_recall = weighted_r / total;
  out.weighted_f1 = weighted_f / total;
  // Every row has one actual and one predicted class, so the counts pooled over classes give the same ratio for all three.
  out.micro_precision = out.micro_recall = out.micro_f1 = out.accuracy;
  out.balanced_accuracy = out.macro_recall;
  out.log_loss = loss / total;
  out.brier = squared / total;
  out.macro_auc = counted_auc ? auc_sum / static_cast<double>(counted_auc) : kNaN;

  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  out.confusion = pluss::make_series(confusion, {classes, classes}, cfg);
  out.support = vector_series_(support);
  out.precision = vector_series_(precision);
  out.recall = vector_series_(recall);
  out.f1 = vector_series_(f1);
  out.auc = vector_series_(auc);
  return out;
}

Series predict(const Series& probability) {
  const char* op = "subsp::stats::classification::predict";
  std::int64_t rows = 0, classes = 0;
  const auto p = host_matrix_(probability, op, "probability", rows, classes);
  PLUSS_CHECK(classes >= 2, std::string(op) + ": probability needs at least two classes");
  std::vector<double> out(static_cast<std::size_t>(rows), kNaN);
  for (std::int64_t i = 0; i < rows; ++i) {
    const double* row = p.data() + i * classes;
    bool missing = false;
    for (std::int64_t k = 0; k < classes; ++k) {
      missing = missing || std::isnan(row[k]);
      PLUSS_CHECK(std::isnan(row[k]) || (row[k] >= 0.0 && row[k] <= 1.0), std::string(op) + ": probability must be between 0 and 1");
    }
    if (!missing) out[static_cast<std::size_t>(i)] = static_cast<double>(argmax_(row, classes));
  }
  return vector_series_(out);
}

}  // namespace pluss::subsp::stats::classification

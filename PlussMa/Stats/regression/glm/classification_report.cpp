#include "pluss/subsp/stats/classification.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"
#include "pluss/subsp/stats/inference/confidence_intervals.h"
#include "pluss/subsp/stats/inference/hypothesis_testing.h"
#include "pluss/subsp/stats/tails.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace pluss::subsp::stats::classification {
namespace {

namespace tails = pluss::subsp::stats::tails;

using pluss::ScalarType;
using pluss::Series;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kProbabilityFloor = 1e-15;
constexpr double kRowSumTolerance = 1e-6;

double ratio_(double numerator, double denominator) { return denominator > 0.0 ? numerator / denominator : kNaN; }


// The Wilson score interval of a share hits / n at confidence 1 - alpha; NaN when n is 0.
void wilson_(double hits, double n, double alpha, double& lower, double& upper) {
  const auto ci = pluss::subsp::stats::inference::interval::wilson(hits, n, 1.0 - alpha);
  lower = ci.lower;
  upper = ci.upper;
}

struct Roc {
  double auc = kNaN, ks = kNaN, average_precision = kNaN;
};

// The AUC, the KS statistic and the average precision of 0/1 outcomes `y` scored by `p`; every row that shares a score is taken together.
Roc curve_(const std::vector<double>& y, const std::vector<double>& p) {
  std::vector<std::size_t> order(y.size());
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return p[a] > p[b]; });
  double positives = 0.0, negatives = 0.0;
  for (const double v : y) (v == 1.0 ? positives : negatives) += 1.0;
  Roc out;
  if (positives <= 0.0) return out;
  double tp = 0.0, fp = 0.0, area = 0.0, ks = 0.0, ap = 0.0, last_recall = 0.0;
  for (std::size_t at = 0; at < order.size();) {
    const double value = p[order[at]];
    double step_tp = 0.0, step_fp = 0.0;
    for (; at < order.size() && p[order[at]] == value; ++at) (y[order[at]] == 1.0 ? step_tp : step_fp) += 1.0;
    area += step_fp * (2.0 * tp + step_tp) / 2.0;
    tp += step_tp;
    fp += step_fp;
    const double recall = tp / positives;
    ap += (recall - last_recall) * (tp / (tp + fp));
    last_recall = recall;
    if (negatives > 0.0) ks = std::max(ks, std::abs(recall - fp / negatives));
  }
  out.average_precision = ap;
  if (negatives > 0.0) {
    out.auc = area / (positives * negatives);
    out.ks = ks;
  }
  return out;
}

Series vector_series_(const std::vector<double>& values) {
  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  return pluss::make_series(values, {static_cast<std::int64_t>(values.size())}, cfg);
}

std::string class_label_(std::size_t k) { return std::to_string(k); }

}  // namespace

ClassReport report(const Series& truth, const Series& probability, const ReportOptions& options) {
  const char* op = "subsp::stats::classification::report";
  PLUSS_CHECK(options.alpha > 0.0 && options.alpha < 1.0, std::string(op) + ": alpha must be between 0 and 1");
  PLUSS_CHECK(options.bins >= 1, std::string(op) + ": bins must be at least 1");
  PLUSS_CHECK(options.top_k >= 1, std::string(op) + ": top_k must be at least 1");
  PLUSS_CHECK(options.beta > 0.0 && std::isfinite(options.beta), std::string(op) + ": beta must be positive");
  PLUSS_CHECK(truth.dim() == 1, std::string(op) + ": truth must be a rank-one Series");
  PLUSS_CHECK(probability.dim() == 1 || probability.dim() == 2, std::string(op) + ": probability must be [n] or [n, K]");
  const auto y_all = truth.to(pluss::pCPU, ScalarType::Float64).host<double>();
  const std::int64_t rows = probability.size(0);
  std::int64_t classes = probability.dim() == 1 ? 2 : probability.size(1);
  PLUSS_CHECK(static_cast<std::int64_t>(y_all.size()) == rows, std::string(op) + ": truth and probability must have the same number of rows");
  PLUSS_CHECK(classes >= 2, std::string(op) + ": probability needs at least two classes");
  std::vector<double> p_all = probability.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  if (probability.dim() == 1) {   // the probability of class 1 only
    std::vector<double> both(static_cast<std::size_t>(rows) * 2);
    for (std::int64_t i = 0; i < rows; ++i) {
      both[static_cast<std::size_t>(2 * i)] = std::isnan(p_all[static_cast<std::size_t>(i)]) ? kNaN : 1.0 - p_all[static_cast<std::size_t>(i)];
      both[static_cast<std::size_t>(2 * i + 1)] = p_all[static_cast<std::size_t>(i)];
    }
    p_all = both;
  }
  const auto K = static_cast<std::size_t>(classes);
  PLUSS_CHECK(options.class_names.empty() || options.class_names.size() == K,
              std::string(op) + ": class_names needs one name for each of the " + std::to_string(classes) + " classes");
  const bool two = K == 2;
  PLUSS_CHECK(!two || (options.threshold >= 0.0 && options.threshold <= 1.0), std::string(op) + ": threshold must be between 0 and 1");

  ClassReport out;
  out.classes = classes;
  out.threshold = two ? options.threshold : kNaN;
  for (std::size_t k = 0; k < K; ++k) out.class_names.push_back(options.class_names.empty() ? class_label_(k) : options.class_names[k]);

  std::vector<std::size_t> y;
  std::vector<double> p;
  for (std::int64_t i = 0; i < rows; ++i) {
    const double* row = p_all.data() + static_cast<std::size_t>(i) * K;
    bool missing = std::isnan(y_all[static_cast<std::size_t>(i)]);
    for (std::size_t k = 0; k < K; ++k) missing = missing || std::isnan(row[k]);
    if (missing) {
      PLUSS_CHECK(options.drop_missing, std::string(op) + ": row " + std::to_string(i) + " has a missing value");
      ++out.dropped_observations;
      continue;
    }
    const double label = y_all[static_cast<std::size_t>(i)];
    PLUSS_CHECK(label >= 0.0 && label < static_cast<double>(classes) && label == std::floor(label),
                std::string(op) + ": truth must be a class number from 0 to " + std::to_string(classes - 1));
    double sum = 0.0;
    for (std::size_t k = 0; k < K; ++k) {
      PLUSS_CHECK(row[k] >= 0.0 && row[k] <= 1.0, std::string(op) + ": probability must be between 0 and 1");
      sum += row[k];
    }
    PLUSS_CHECK(std::abs(sum - 1.0) <= kRowSumTolerance, std::string(op) + ": the probabilities of a row must add up to 1");
    y.push_back(static_cast<std::size_t>(label));
    p.insert(p.end(), row, row + K);
  }
  const std::size_t n = y.size();
  PLUSS_CHECK(n > 0, std::string(op) + ": no complete rows to score");
  out.nobs = static_cast<std::int64_t>(n);
  const double N = static_cast<double>(n);
  const double z = tails::normal_isf(0.5 * options.alpha);

  // Predicted classes, the confusion matrix and the confidence of every row.
  std::vector<std::size_t> predicted(n);
  std::vector<double> confidence(n);
  std::vector<double> cm(K * K, 0.0), support(K, 0.0), predicted_count(K, 0.0);
  double correct = 0.0, topk_hits = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    const double* row = p.data() + i * K;
    std::size_t best = 0;
    if (two) best = row[1] >= options.threshold ? 1 : 0;
    else for (std::size_t k = 1; k < K; ++k) if (row[k] > row[best]) best = k;
    predicted[i] = best;
    confidence[i] = row[best];
    cm[y[i] * K + best] += 1.0;
    support[y[i]] += 1.0;
    predicted_count[best] += 1.0;
    if (best == y[i]) correct += 1.0;
    std::int64_t larger = 0;
    for (std::size_t k = 0; k < K; ++k) if (row[k] > row[y[i]]) ++larger;
    if (larger < options.top_k) topk_hits += 1.0;
  }
  const auto kk = [&](std::size_t r, std::size_t c) { return cm[r * K + c]; };
  const double kappa_cap = 1.0;
  (void)kappa_cap;

  // Per class, one against the rest.
  std::vector<std::vector<double>> v(32, std::vector<double>(K, kNaN));
  enum { Prev, Prec, Rec, Spec, Npv, Fpr, Fnr, Fdr, For, F1, Fb, Jac, Bal, Gm, Inf, Mark, Mcc, LrP, LrN, Dor, RecLo, RecHi, PrecLo, PrecHi, Auc, Gini, Ap, Ks, Brier, Loss, Fisher };
  double sum_tp = 0.0, sum_fp = 0.0, sum_fn = 0.0, sum_tn = 0.0;
  const double b2 = options.beta * options.beta;
  for (std::size_t k = 0; k < K; ++k) {
    const double tp = kk(k, k), fp = predicted_count[k] - tp, fn = support[k] - tp, tn = N - tp - fp - fn;
    sum_tp += tp; sum_fp += fp; sum_fn += fn; sum_tn += tn;
    v[Prev][k] = support[k] / N;
    v[Prec][k] = ratio_(tp, tp + fp);
    v[Rec][k] = ratio_(tp, tp + fn);
    v[Spec][k] = ratio_(tn, tn + fp);
    v[Npv][k] = ratio_(tn, tn + fn);
    v[Fpr][k] = ratio_(fp, fp + tn);
    v[Fnr][k] = ratio_(fn, fn + tp);
    v[Fdr][k] = ratio_(fp, fp + tp);
    v[For][k] = ratio_(fn, fn + tn);
    v[F1][k] = ratio_(2.0 * tp, 2.0 * tp + fp + fn);
    v[Fb][k] = ratio_((1.0 + b2) * tp, (1.0 + b2) * tp + b2 * fn + fp);
    v[Jac][k] = ratio_(tp, tp + fp + fn);
    v[Bal][k] = 0.5 * (v[Rec][k] + v[Spec][k]);
    v[Gm][k] = std::sqrt(v[Rec][k] * v[Spec][k]);
    v[Inf][k] = v[Rec][k] + v[Spec][k] - 1.0;
    v[Mark][k] = v[Prec][k] + v[Npv][k] - 1.0;
    v[Mcc][k] = ratio_(tp * tn - fp * fn, std::sqrt((tp + fp) * (tp + fn) * (tn + fp) * (tn + fn)));
    v[LrP][k] = v[Fpr][k] > 0.0 ? v[Rec][k] / v[Fpr][k] : (v[Rec][k] > 0.0 ? std::numeric_limits<double>::infinity() : kNaN);
    v[LrN][k] = v[Spec][k] > 0.0 ? v[Fnr][k] / v[Spec][k] : (v[Fnr][k] > 0.0 ? std::numeric_limits<double>::infinity() : kNaN);
    v[Fisher][k] = pluss::subsp::stats::inference::hypothesis::fisher_exact(tp, fn, fp, tn, [] { pluss::subsp::stats::inference::hypothesis::FisherOptions o; o.tail = pluss::subsp::stats::inference::hypothesis::Tail::Right; return o; }()).pvalue;
    v[Dor][k] = ratio_(tp * tn, fp * fn);
    if (fp * fn == 0.0 && tp * tn > 0.0) v[Dor][k] = std::numeric_limits<double>::infinity();
    wilson_(tp, tp + fn, options.alpha, v[RecLo][k], v[RecHi][k]);
    wilson_(tp, tp + fp, options.alpha, v[PrecLo][k], v[PrecHi][k]);
    std::vector<double> is_class(n), score(n);
    double brier = 0.0, loss = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      is_class[i] = y[i] == k ? 1.0 : 0.0;
      score[i] = p[i * K + k];
      brier += (score[i] - is_class[i]) * (score[i] - is_class[i]);
      if (y[i] == k) loss -= std::log(std::min(1.0 - kProbabilityFloor, std::max(kProbabilityFloor, score[i])));
    }
    const auto roc = curve_(is_class, score);
    v[Auc][k] = roc.auc;
    v[Gini][k] = 2.0 * roc.auc - 1.0;
    v[Ap][k] = roc.average_precision;
    v[Ks][k] = roc.ks;
    v[Brier][k] = brier / N;
    v[Loss][k] = support[k] > 0.0 ? loss / support[k] : kNaN;
  }

  // Averages over classes. A class whose ratio is undefined is left out of the macro mean, and of the weighted mean with its rows.
  const auto mean_of = [&](const std::vector<double>& values, bool weighted) {
    double total = 0.0, weight = 0.0;
    for (std::size_t k = 0; k < K; ++k) {
      if (!std::isfinite(values[k])) continue;
      const double w = weighted ? support[k] : 1.0;
      total += w * values[k];
      weight += w;
    }
    return weight > 0.0 ? total / weight : kNaN;
  };
  const auto fill = [&](ClassAverages& a, bool weighted) {
    a.precision = mean_of(v[Prec], weighted);
    a.recall = mean_of(v[Rec], weighted);
    a.f1 = mean_of(v[F1], weighted);
    a.specificity = mean_of(v[Spec], weighted);
    a.jaccard = mean_of(v[Jac], weighted);
    a.geometric_mean = mean_of(v[Gm], weighted);
  };
  fill(out.macro, false);
  fill(out.weighted, true);
  out.micro.precision = ratio_(sum_tp, sum_tp + sum_fp);
  out.micro.recall = ratio_(sum_tp, sum_tp + sum_fn);
  out.micro.f1 = ratio_(2.0 * sum_tp, 2.0 * sum_tp + sum_fp + sum_fn);
  out.micro.specificity = ratio_(sum_tn, sum_tn + sum_fp);
  out.micro.jaccard = ratio_(sum_tp, sum_tp + sum_fp + sum_fn);
  out.micro.geometric_mean = std::sqrt(out.micro.recall * out.micro.specificity);

  // Overall.
  out.accuracy = correct / N;
  wilson_(correct, N, options.alpha, out.accuracy_lower, out.accuracy_upper);
  out.error_rate = 1.0 - out.accuracy;
  out.balanced_accuracy = out.macro.recall;
  const double largest = *std::max_element(support.begin(), support.end());
  out.no_information_rate = largest / N;
  {
    pluss::subsp::stats::inference::hypothesis::BinomTestOptions o;
    o.null_proportion = out.no_information_rate;
    o.tail = pluss::subsp::stats::inference::hypothesis::Tail::Right;
    out.accuracy_p_value = pluss::subsp::stats::inference::hypothesis::binomtest(correct, N, o).pvalue;
  }
  {
    double pt = 0.0, pp = 0.0, tt = 0.0;
    for (std::size_t k = 0; k < K; ++k) { pt += predicted_count[k] * support[k]; pp += predicted_count[k] * predicted_count[k]; tt += support[k] * support[k]; }
    out.mcc = ratio_(correct * N - pt, std::sqrt((N * N - pp) * (N * N - tt)));
  }
  // Agreement between the actual and the predicted class: Cohen's kappa, unweighted and with quadratic weights, from the hypothesis-testing module.
  {
    namespace hyp = pluss::subsp::stats::inference::hypothesis;
    const auto table = pluss::make_series(cm, {static_cast<std::int64_t>(K), static_cast<std::int64_t>(K)},
                                          pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU));
    hyp::KappaOptions ko;
    ko.alpha = options.alpha;
    const auto kappa = hyp::cohen_kappa(table, ko);
    ko.weights = hyp::KappaOptions::Weights::Quadratic;
    out.kappa = kappa.kappa;
    out.kappa_quadratic = hyp::cohen_kappa(table, ko).kappa;
    out.kappa_std_error = kappa.std_error;
    out.kappa_z = kappa.z;
    out.kappa_p_value = kappa.pvalue;
    out.kappa_lower = kappa.lower;
    out.kappa_upper = kappa.upper;
  }
  // Pearson chi-square of independence between the actual and the predicted class, from the hypothesis-testing module. It needs every
  // row and column of the table to hold some rows, so the classes that never occur or are never predicted are left out of the table.
  {
    std::vector<std::size_t> live_r, live_c;
    for (std::size_t k = 0; k < K; ++k) {
      if (support[k] > 0.0) live_r.push_back(k);
      if (predicted_count[k] > 0.0) live_c.push_back(k);
    }
    out.independence.statistic = out.independence.df = out.independence.p_value = kNaN;
    if (live_r.size() >= 2 && live_c.size() >= 2) {
      std::vector<double> table;
      for (const auto r : live_r)
        for (const auto c : live_c) table.push_back(kk(r, c));
      const auto chi = pluss::subsp::stats::inference::hypothesis::chisq_indep(
          pluss::make_series(table, {static_cast<std::int64_t>(live_r.size()), static_cast<std::int64_t>(live_c.size())},
                             pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU)),
          options.alpha);
      out.independence.statistic = chi.stat;
      out.independence.df = chi.dof;
      out.independence.p_value = chi.pvalue;
    }
  }
  // Symmetry of the errors: McNemar for two classes, Bowker for more.
  {
    const auto sym = pluss::subsp::stats::inference::hypothesis::symmetry_test(
        pluss::make_series(cm, {static_cast<std::int64_t>(K), static_cast<std::int64_t>(K)}, pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU)));
    out.symmetry.statistic = sym.stat;
    out.symmetry.df = sym.dof;
    out.symmetry.p_value = sym.pvalue;
  }
  out.top_k_accuracy = topk_hits / N;
  {
    double loss = 0.0, squared = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      loss -= std::log(std::min(1.0 - kProbabilityFloor, std::max(kProbabilityFloor, p[i * K + y[i]])));
      for (std::size_t k = 0; k < K; ++k) { const double miss = p[i * K + k] - (y[i] == k ? 1.0 : 0.0); squared += miss * miss; }
    }
    out.log_loss = loss / N;
    // With two classes the usual Brier score is the squared error of the probability of class 1 alone, which is half the sum over both classes.
    out.brier = squared / N / (K == 2 ? 2.0 : 1.0);
  }
  out.macro_auc = mean_of(v[Auc], false);
  out.macro_average_precision = mean_of(v[Ap], false);
  {
    double total = 0.0;
    std::size_t pairs = 0;
    for (std::size_t a = 0; a < K; ++a)
      for (std::size_t b = a + 1; b < K; ++b) {
        std::vector<double> ya, sa, yb, sb;
        for (std::size_t i = 0; i < n; ++i) {
          if (y[i] != a && y[i] != b) continue;
          ya.push_back(y[i] == a ? 1.0 : 0.0); sa.push_back(p[i * K + a]);
          yb.push_back(y[i] == b ? 1.0 : 0.0); sb.push_back(p[i * K + b]);
        }
        const double x = curve_(ya, sa).auc, w = curve_(yb, sb).auc;
        if (std::isfinite(x) && std::isfinite(w)) { total += 0.5 * (x + w); ++pairs; }
      }
    out.hand_till_auc = pairs ? total / static_cast<double>(pairs) : kNaN;
  }

  // Calibration of the confidence of the predicted class.
  {
    const auto bins = static_cast<std::size_t>(options.bins);
    std::vector<double> count(bins, 0.0), conf(bins, 0.0), acc(bins, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      const auto at = std::min(bins - 1, static_cast<std::size_t>(confidence[i] * static_cast<double>(bins)));
      count[at] += 1.0;
      conf[at] += confidence[i];
      acc[at] += predicted[i] == y[i] ? 1.0 : 0.0;
    }
    double ece = 0.0, mce = 0.0;
    for (std::size_t b = 0; b < bins; ++b) {
      if (count[b] == 0.0) { conf[b] = acc[b] = kNaN; continue; }
      conf[b] /= count[b];
      acc[b] /= count[b];
      const double gap = std::abs(acc[b] - conf[b]);
      ece += count[b] / N * gap;
      mce = std::max(mce, gap);
    }
    out.expected_calibration_error = ece;
    out.max_calibration_error = mce;
    {
      // Hosmer-Lemeshow: the squared gap of each bin's accuracy from its confidence, over the variance of a share with that confidence.
      double chi = 0.0, used = 0.0;
      for (std::size_t b = 0; b < bins; ++b) {
        if (count[b] == 0.0 || !(conf[b] > 0.0 && conf[b] < 1.0)) continue;
        chi += count[b] * (acc[b] - conf[b]) * (acc[b] - conf[b]) / (conf[b] * (1.0 - conf[b]));
        used += 1.0;
      }
      out.calibration.statistic = used > 2.0 ? chi : kNaN;
      out.calibration.df = used > 2.0 ? used - 2.0 : kNaN;
      out.calibration.p_value = used > 2.0 ? tails::chi2_sf(chi, used - 2.0) : kNaN;
    }
    out.bin_count = vector_series_(count);
    out.bin_confidence = vector_series_(conf);
    out.bin_accuracy = vector_series_(acc);
  }

  // Two classes: the best thresholds on these rows, tried at every distinct probability of class 1.
  out.youden_threshold = out.youden_value = out.best_f1_threshold = out.best_f1_value = kNaN;
  if (two) {
    std::vector<double> levels;
    for (std::size_t i = 0; i < n; ++i) levels.push_back(p[i * 2 + 1]);
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
    double best_j = -2.0, best_f = -1.0;
    for (const double t : levels) {
      double tp = 0.0, fp = 0.0, fn = 0.0, tn = 0.0;
      for (std::size_t i = 0; i < n; ++i) {
        const bool hit = p[i * 2 + 1] >= t;
        if (y[i] == 1) (hit ? tp : fn) += 1.0; else (hit ? fp : tn) += 1.0;
      }
      const double j = ratio_(tp, tp + fn) + ratio_(tn, tn + fp) - 1.0, f = ratio_(2.0 * tp, 2.0 * tp + fp + fn);
      if (std::isfinite(j) && j > best_j) { best_j = j; out.youden_threshold = t; out.youden_value = j; }
      if (std::isfinite(f) && f > best_f) { best_f = f; out.best_f1_threshold = t; out.best_f1_value = f; }
    }
  }

  out.confusion = pluss::make_series(cm, {classes, classes}, pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU));
  out.support = vector_series_(support);
  out.predicted = vector_series_(predicted_count);
  out.prevalence = vector_series_(v[Prev]);
  out.precision = vector_series_(v[Prec]);
  out.recall = vector_series_(v[Rec]);
  out.specificity = vector_series_(v[Spec]);
  out.npv = vector_series_(v[Npv]);
  out.fpr = vector_series_(v[Fpr]);
  out.fnr = vector_series_(v[Fnr]);
  out.fdr = vector_series_(v[Fdr]);
  out.for_rate = vector_series_(v[For]);
  out.f1 = vector_series_(v[F1]);
  out.fbeta = vector_series_(v[Fb]);
  out.jaccard = vector_series_(v[Jac]);
  out.class_balanced_accuracy = vector_series_(v[Bal]);
  out.geometric_mean = vector_series_(v[Gm]);
  out.informedness = vector_series_(v[Inf]);
  out.markedness = vector_series_(v[Mark]);
  out.class_mcc = vector_series_(v[Mcc]);
  out.lr_positive = vector_series_(v[LrP]);
  out.lr_negative = vector_series_(v[LrN]);
  out.odds_ratio = vector_series_(v[Dor]);
  out.recall_lower = vector_series_(v[RecLo]);
  out.recall_upper = vector_series_(v[RecHi]);
  out.precision_lower = vector_series_(v[PrecLo]);
  out.precision_upper = vector_series_(v[PrecHi]);
  out.auc = vector_series_(v[Auc]);
  out.gini = vector_series_(v[Gini]);
  out.average_precision = vector_series_(v[Ap]);
  out.ks = vector_series_(v[Ks]);
  out.class_brier = vector_series_(v[Brier]);
  out.class_log_loss = vector_series_(v[Loss]);
  out.fisher_p_value = vector_series_(v[Fisher]);
  return out;
}

ClassReport report(const MultinomialFitResult& fit, const Series& truth, const ReportOptions& options) {
  PLUSS_CHECK(fit.fitted_probabilities.defined(), "subsp::stats::classification::report: the fit is empty");
  PLUSS_CHECK(truth.dim() == 1 && truth.size(0) == fit.fitted_probabilities.size(0),
              "subsp::stats::classification::report: truth must have one class for each row the fit used");
  return report(truth, fit.fitted_probabilities, options);
}

namespace {

std::string num_(double x, int digits = 4) {
  if (std::isnan(x)) return "nan";
  if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
  std::ostringstream o;
  o << std::fixed << std::setprecision(digits) << x;
  return o.str();
}

std::string whole_(double x) { return std::isfinite(x) ? std::to_string(static_cast<long long>(std::llround(x))) : "nan"; }

constexpr int kWidth = 78;
constexpr int kNameWidth = 14;
constexpr int kColumns = 5;
constexpr int kColumnWidth = (kWidth - kNameWidth) / kColumns;

std::string rule_(char c) { return std::string(kWidth, c) + "\n"; }

std::string clip_(const std::string& s, std::size_t width) { return s.size() <= width ? s : s.substr(0, width); }

// A table with a row for each class and the given columns, in blocks of five.
void class_table_(std::ostream& os, const ClassReport& r, const std::vector<std::pair<std::string, std::vector<double>>>& columns, bool whole_first = false) {
  for (std::size_t start = 0; start < columns.size(); start += kColumns) {
    const std::size_t stop = std::min(columns.size(), start + static_cast<std::size_t>(kColumns));
    os << std::left << std::setw(kNameWidth) << "label";
    for (std::size_t c = start; c < stop; ++c) os << std::right << std::setw(kColumnWidth) << clip_(columns[c].first, kColumnWidth - 1);
    os << '\n' << rule_('-');
    for (std::size_t k = 0; k < r.class_names.size(); ++k) {
      os << std::left << std::setw(kNameWidth) << clip_(r.class_names[k], kNameWidth - 1);
      for (std::size_t c = start; c < stop; ++c)
        os << std::right << std::setw(kColumnWidth) << ((whole_first && c < 2 && start == 0) ? whole_(columns[c].second[k]) : num_(columns[c].second[k]));
      os << '\n';
    }
    os << '\n';
  }
}

std::vector<double> host_(const Series& s) { return s.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>(); }

}  // namespace

static std::ostream& print_(std::ostream& os, const ClassReport& r) {
  PLUSS_CHECK(r.confusion.defined(), "subsp::stats::classification::summary: the report is empty");
  const auto K = static_cast<std::size_t>(r.classes);
  const auto row = [&](const std::string& l1, const std::string& v1, const std::string& l2, const std::string& v2) {
    os << std::left << std::setw(22) << l1 << std::right << std::setw(16) << v1 << "   " << std::left << std::setw(22) << l2 << std::right << std::setw(15) << v2 << '\n';
  };
  const std::string two = std::isnan(r.threshold) ? "argmax" : num_(r.threshold);
  os << "                          Classification Summary                              \n" << rule_('=');
  row("Rows scored:", whole_(static_cast<double>(r.nobs)), "Accuracy:", num_(r.accuracy));
  row("Rows left out:", whole_(static_cast<double>(r.dropped_observations)), "  interval low:", num_(r.accuracy_lower));
  row("Classes:", whole_(static_cast<double>(r.classes)), "  interval high:", num_(r.accuracy_upper));
  row(std::isnan(r.threshold) ? "Predicted as:" : "Threshold:", two, "Error rate:", num_(r.error_rate));
  row("No-information rate:", num_(r.no_information_rate), "Acc > NIR p-value:", num_(r.accuracy_p_value));
  row("Balanced accuracy:", num_(r.balanced_accuracy), "Top-k accuracy:", num_(r.top_k_accuracy));
  row("MCC:", num_(r.mcc), "Cohen kappa:", num_(r.kappa));
  row("Quadratic kappa:", num_(r.kappa_quadratic), "Log loss:", num_(r.log_loss));
  row("Brier score:", num_(r.brier), "Macro ROC AUC:", num_(r.macro_auc));
  row("Hand-Till AUC:", num_(r.hand_till_auc), "Macro avg precision:", num_(r.macro_average_precision));
  row("Expected calib. error:", num_(r.expected_calibration_error), "Max calib. error:", num_(r.max_calibration_error));
  os << rule_('=') << '\n';

  os << "Rates of each class against the rest\n" << rule_('=');
  class_table_(os, r,
               {{"support", host_(r.support)}, {"predicted", host_(r.predicted)}, {"prevalence", host_(r.prevalence)}, {"precision", host_(r.precision)}, {"recall", host_(r.recall)},
                {"specificity", host_(r.specificity)}, {"npv", host_(r.npv)}, {"f1", host_(r.f1)}, {"f-beta", host_(r.fbeta)}, {"jaccard", host_(r.jaccard)},
                {"fpr", host_(r.fpr)}, {"fnr", host_(r.fnr)}, {"fdr", host_(r.fdr)}, {"for", host_(r.for_rate)}, {"bal. acc.", host_(r.class_balanced_accuracy)},
                {"geom. mean", host_(r.geometric_mean)}, {"inform.", host_(r.informedness)}, {"mark.", host_(r.markedness)}, {"mcc", host_(r.class_mcc)}, {"gini", host_(r.gini)},
                {"roc auc", host_(r.auc)}, {"avg prec.", host_(r.average_precision)}, {"ks", host_(r.ks)}, {"brier", host_(r.class_brier)}, {"log loss", host_(r.class_log_loss)},
                {"LR+", host_(r.lr_positive)}, {"LR-", host_(r.lr_negative)}, {"odds ratio", host_(r.odds_ratio)}, {"recall lo", host_(r.recall_lower)}, {"recall hi", host_(r.recall_upper)},
                {"prec. low", host_(r.precision_lower)}, {"prec. high", host_(r.precision_upper)}},
               true);

  os << "Hypothesis tests\n" << rule_('=');
  os << std::left << std::setw(48) << "test" << std::right << std::setw(12) << "statistic" << std::setw(6) << "df" << std::setw(12) << "p-value" << '\n' << rule_('-');
  const auto test_row = [&](const char* name, double statistic, double df, double p) {
    os << std::left << std::setw(48) << name << std::right << std::setw(12) << num_(statistic) << std::setw(6) << (std::isnan(df) ? "" : whole_(df)) << std::setw(12) << num_(p) << '\n';
  };
  test_row("accuracy above no-information rate (binomial)", r.accuracy, kNaN, r.accuracy_p_value);
  test_row("agreement above chance, kappa = 0 (z)", r.kappa_z, kNaN, r.kappa_p_value);
  test_row("actual and predicted independent (chi-square)", r.independence.statistic, r.independence.df, r.independence.p_value);
  test_row(r.classes == 2 ? "errors symmetric (McNemar)" : "errors symmetric (Bowker)", r.symmetry.statistic, r.symmetry.df, r.symmetry.p_value);
  test_row("confidence matches accuracy (Hosmer-Lemeshow)", r.calibration.statistic, r.calibration.df, r.calibration.p_value);
  os << "kappa " << num_(r.kappa) << ", standard error " << num_(r.kappa_std_error) << ", interval " << num_(r.kappa_lower) << " to " << num_(r.kappa_upper) << '\n';
  os << "each class found better than chance (Fisher exact, one-sided p): ";
  const auto fisher = host_(r.fisher_p_value);
  for (std::size_t k = 0; k < K; ++k) os << (k ? ", " : "") << r.class_names[k] << " " << num_(fisher[k]);
  os << "\n\n";

  os << "Averages over the classes\n" << rule_('=');
  os << std::left << std::setw(12) << "average";
  for (const char* name : {"precision", "recall", "f1", "spec.", "jaccard", "geom."}) os << std::right << std::setw(11) << name;
  os << '\n' << rule_('-');
  const auto average_row = [&](const char* label, const ClassAverages& a) {
    os << std::left << std::setw(12) << label;
    for (const double x : {a.precision, a.recall, a.f1, a.specificity, a.jaccard, a.geometric_mean}) os << std::right << std::setw(11) << num_(x);
    os << '\n';
  };
  average_row("macro", r.macro);
  average_row("weighted", r.weighted);
  average_row("micro", r.micro);
  os << '\n';

  const auto cells = host_(r.confusion);
  const auto matrix = [&](const char* title, bool share) {
    os << title << '\n' << rule_('=');
    os << std::left << std::setw(kNameWidth) << "actual \\ pred.";
    for (std::size_t c = 0; c < K; ++c) os << std::right << std::setw(10) << clip_(r.class_names[c], 9);
    os << std::right << std::setw(10) << "total" << '\n' << rule_('-');
    for (std::size_t a = 0; a < K; ++a) {
      double total = 0.0;
      for (std::size_t c = 0; c < K; ++c) total += cells[a * K + c];
      os << std::left << std::setw(kNameWidth) << clip_(r.class_names[a], kNameWidth - 1);
      for (std::size_t c = 0; c < K; ++c) os << std::right << std::setw(10) << (share ? num_(total > 0.0 ? cells[a * K + c] / total : kNaN, 3) : whole_(cells[a * K + c]));
      os << std::right << std::setw(10) << (share ? num_(total > 0.0 ? 1.0 : kNaN, 3) : whole_(total)) << '\n';
    }
    os << '\n';
  };
  matrix("Confusion matrix: rows counted", false);
  matrix("Confusion matrix: share of each actual class", true);

  os << "Calibration of the confidence in the predicted class\n" << rule_('=');
  os << std::left << std::setw(kNameWidth) << "confidence" << std::right << std::setw(12) << "rows" << std::setw(16) << "mean confidence" << std::setw(12) << "accuracy" << std::setw(12) << "gap" << '\n' << rule_('-');
  const auto count = host_(r.bin_count), conf = host_(r.bin_confidence), acc = host_(r.bin_accuracy);
  for (std::size_t b = 0; b < count.size(); ++b) {
    if (count[b] == 0.0) continue;
    const double lo = static_cast<double>(b) / static_cast<double>(count.size()), hi = static_cast<double>(b + 1) / static_cast<double>(count.size());
    os << std::left << std::setw(kNameWidth) << (num_(lo, 2) + "-" + num_(hi, 2)) << std::right << std::setw(12) << whole_(count[b]) << std::setw(16) << num_(conf[b])
       << std::setw(12) << num_(acc[b]) << std::setw(12) << num_(acc[b] - conf[b]) << '\n';
  }
  os << '\n';

  if (!std::isnan(r.youden_threshold)) {
    os << "Best thresholds for these rows (class 1)\n" << rule_('=');
    os << std::left << std::setw(30) << "maximises" << std::right << std::setw(14) << "threshold" << std::setw(14) << "value" << '\n' << rule_('-');
    os << std::left << std::setw(30) << "Youden's J (recall + spec. - 1)" << std::right << std::setw(14) << num_(r.youden_threshold) << std::setw(14) << num_(r.youden_value) << '\n';
    os << std::left << std::setw(30) << "F1 of class 1" << std::right << std::setw(14) << num_(r.best_f1_threshold) << std::setw(14) << num_(r.best_f1_value) << '\n';
  }
  return os;
}

std::string summary(const ClassReport& r) {
  std::ostringstream oss;
  print_(oss, r);
  return oss.str();
}

std::string summary(const Series& truth, const Series& probability, const ReportOptions& options) { return summary(report(truth, probability, options)); }

std::string summary(const MultinomialFitResult& fit, const Series& truth, const ReportOptions& options) { return summary(report(fit, truth, options)); }

}  // namespace pluss::subsp::stats::classification

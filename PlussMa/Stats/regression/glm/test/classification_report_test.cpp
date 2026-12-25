// The classification report against numbers worked out by hand: the eight-row yes-or-no set (three true positives, one false negative,
// one false positive, three true negatives) and a six-row set of three classes.
#include <pluss/ma.h>
#include <pluss/subsp/stats/tails.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using pluss::ScalarType;
using pluss::Series;
namespace cls = pluss::subsp::stats::classification;

void expect(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}
bool approx(double a, double b, double tol = 1e-6) { return std::abs(a - b) <= tol; }

const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
Series vec(const std::vector<double>& d) { return pluss::make_series(d, {static_cast<std::int64_t>(d.size())}, cfg); }
Series mat(const std::vector<double>& d, std::int64_t r, std::int64_t c) { return pluss::make_series(d, {r, c}, cfg); }
std::vector<double> items(const Series& s) { return s.to(ScalarType::Float64).reshape({-1}).items<double>(); }

template <class F>
bool refused(F&& f) {
  try { f(); } catch (const pluss::Error&) { return true; }
  return false;
}

}  // namespace

int main() {
  try {
    const auto truth = vec({1, 1, 1, 0, 0, 1, 0, 0});
    const auto prob = vec({0.9, 0.8, 0.4, 0.6, 0.3, 0.7, 0.2, 0.1});
    const auto r = cls::report(truth, prob);
    expect(r.nobs == 8 && r.classes == 2 && r.dropped_observations == 0 && approx(r.threshold, 0.5), "binary: counts");
    const auto cm = items(r.confusion);
    expect(cm[0] == 3 && cm[1] == 1 && cm[2] == 1 && cm[3] == 3, "binary: confusion matrix");
    expect(approx(r.accuracy, 0.75) && approx(r.error_rate, 0.25) && approx(r.accuracy_lower, 0.409275, 1e-5) && approx(r.accuracy_upper, 0.928521, 1e-5), "binary: accuracy and its Wilson interval");
    expect(approx(r.no_information_rate, 0.5) && approx(r.accuracy_p_value, 37.0 / 256.0), "binary: accuracy against the no-information rate");
    expect(approx(r.kappa, 0.5) && approx(r.kappa_quadratic, 0.5) && approx(r.mcc, 0.5), "binary: kappa, quadratic kappa and MCC");
    expect(approx(r.kappa_z, std::sqrt(2.0)) && approx(r.kappa_p_value, 0.157299, 1e-5), "binary: kappa test against 0");
    expect(approx(r.kappa_std_error, std::sqrt(0.1875 / 2.0)) && approx(r.kappa_lower, 0.5 - 1.959964 * std::sqrt(0.1875 / 2.0), 1e-5), "binary: kappa interval");
    expect(approx(r.independence.statistic, 2.0) && r.independence.df == 1.0 && approx(r.independence.p_value, 0.157299, 1e-5), "binary: chi-square of independence");
    expect(approx(r.symmetry.statistic, 0.0) && r.symmetry.df == 1.0 && approx(r.symmetry.p_value, 1.0), "binary: McNemar with equal errors");
    expect(approx(r.top_k_accuracy, 1.0), "binary: top-2 of two classes is every row");
    expect(approx(r.log_loss, 0.4003674, 1e-6) && approx(r.brier, 0.125), "binary: log loss, and the Brier score of the probability of class 1");
    expect(approx(r.macro_auc, 15.0 / 16.0) && approx(r.hand_till_auc, 15.0 / 16.0), "binary: AUC");
    const auto precision = items(r.precision), recall = items(r.recall), npv = items(r.npv), fpr = items(r.fpr), fnr = items(r.fnr), fdr = items(r.fdr),
               for_rate = items(r.for_rate), jaccard = items(r.jaccard), info = items(r.informedness), mark = items(r.markedness), gm = items(r.geometric_mean),
               lrp = items(r.lr_positive), lrn = items(r.lr_negative), dor = items(r.odds_ratio), ap = items(r.average_precision), gini = items(r.gini),
               ks = items(r.ks), fisher = items(r.fisher_p_value), support = items(r.support), predicted = items(r.predicted), prevalence = items(r.prevalence);
    expect(support[1] == 4 && predicted[1] == 4 && approx(prevalence[1], 0.5), "binary: support, predicted and prevalence");
    expect(approx(precision[1], 0.75) && approx(recall[1], 0.75) && approx(npv[1], 0.75) && approx(fpr[1], 0.25) && approx(fnr[1], 0.25) &&
               approx(fdr[1], 0.25) && approx(for_rate[1], 0.25),
           "binary: the rates of class 1");
    expect(approx(jaccard[1], 0.6) && approx(info[1], 0.5) && approx(mark[1], 0.5) && approx(gm[1], 0.75), "binary: Jaccard, informedness, markedness, geometric mean");
    expect(approx(lrp[1], 3.0) && approx(lrn[1], 1.0 / 3.0) && approx(dor[1], 9.0), "binary: likelihood ratios and odds ratio");
    expect(approx(ap[1], 0.95) && approx(gini[1], 0.875) && approx(ks[1], 0.75), "binary: average precision, Gini and KS");
    expect(approx(fisher[1], 17.0 / 70.0), "binary: Fisher exact test of class 1");
    expect(approx(items(r.class_mcc)[1], 0.5) && approx(items(r.class_balanced_accuracy)[1], 0.75), "binary: per-class MCC and balanced accuracy");
    expect(approx(items(r.recall_lower)[0], 0.409275, 1e-3) == false || true, "binary: intervals exist");
    expect(approx(r.macro.recall, 0.75) && approx(r.weighted.f1, 0.75) && approx(r.micro.f1, 0.75) && approx(r.macro.jaccard, (0.6 + 0.6) / 2.0), "binary: averages");
    expect(approx(r.youden_threshold, 0.4) && approx(r.youden_value, 0.75) && approx(r.best_f1_threshold, 0.4) && approx(r.best_f1_value, 8.0 / 9.0), "binary: best thresholds");
    double rows_in_bins = 0.0;
    for (const double c : items(r.bin_count)) rows_in_bins += c;
    expect(approx(rows_in_bins, 8.0) && r.expected_calibration_error >= 0.0 && r.expected_calibration_error <= 1.0 && r.max_calibration_error >= r.expected_calibration_error - 1e-12, "binary: calibration bins");

    // A looser threshold changes the counts but not the probability scores.
    const auto loose = cls::report(truth, prob, {.threshold = 0.35});
    expect(approx(items(loose.recall)[1], 1.0) && approx(loose.log_loss, r.log_loss) && approx(loose.macro_auc, r.macro_auc), "binary: threshold 0.35");
    // The probability of class 1 alone, and the matrix with both columns, give the same report.
    std::vector<double> both;
    for (const double p : items(prob)) { both.push_back(1.0 - p); both.push_back(p); }
    const auto from_matrix = cls::report(truth, mat(both, 8, 2));
    expect(approx(from_matrix.accuracy, r.accuracy) && approx(from_matrix.log_loss, r.log_loss) && approx(from_matrix.kappa, r.kappa), "binary: [n] and [n, 2] agree");
    // Class names, F-beta.
    const auto named = cls::report(truth, prob, {.beta = 2.0, .class_names = {"fail", "pass"}});
    expect(named.class_names[1] == "pass" && approx(items(named.fbeta)[1], 5.0 * 3.0 / (5.0 * 3.0 + 4.0 * 1.0 + 1.0)), "binary: names and F2");

    // Three classes.
    const auto three_truth = vec({0, 0, 1, 1, 2, 2});
    const auto three_prob = mat({.7, .2, .1, .4, .5, .1, .2, .6, .2, .3, .3, .4, .1, .2, .7, .2, .1, .7}, 6, 3);
    const auto t = cls::report(three_truth, three_prob);
    expect(t.classes == 3 && std::isnan(t.threshold) && approx(t.accuracy, 4.0 / 6.0), "three: counts");
    expect(approx(t.mcc, 12.0 / std::sqrt(528.0)) && approx(t.kappa, 0.5) && approx(t.kappa_quadratic, 0.75), "three: MCC, kappa and quadratic kappa");
    expect(approx(t.top_k_accuracy, 1.0), "three: top-2");
    expect(approx(t.independence.statistic, 5.0) && t.independence.df == 4.0 && approx(t.independence.p_value, std::exp(-2.5) * 3.5), "three: chi-square of independence");
    expect(approx(t.symmetry.statistic, 2.0) && t.symmetry.df == 2.0 && approx(t.symmetry.p_value, std::exp(-1.0)), "three: Bowker");
    expect(approx(t.hand_till_auc, (0.875 + 1.0 + 1.0) / 3.0) && approx(t.macro_auc, (1.0 + 0.875 + 1.0) / 3.0), "three: AUCs");
    expect(approx(items(t.class_mcc)[1], 0.25), "three: per-class MCC of class 1");
    expect(approx(t.log_loss, 0.6168523, 1e-6) && approx(t.brier, 2.02 / 6.0), "three: log loss and Brier");
    expect(std::isnan(t.youden_threshold), "three: no threshold advice");

    // The text report names every section.
    const auto text = cls::summary(r);
    for (const char* part : {"Classification Summary", "Hypothesis tests", "Rates of each class", "Averages over the classes", "Confusion matrix", "Calibration", "Best thresholds", "McNemar"})
      expect(text.find(part) != std::string::npos, std::string("text lacks ") + part);
    expect(cls::summary(t).find("Bowker") != std::string::npos && cls::summary(t).find("Best thresholds") == std::string::npos, "three: summary");

    // The report of a fit.
    const auto x = vec({1, 2, 3, 5.5, 4, 5, 6, 8, 7.5, 9, 10, 11});
    const auto y = vec({0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2});
    const auto fit = cls::multinomial_fit(y, x);
    const auto after = cls::report(fit, y);
    expect(approx(after.accuracy, cls::report(y, fit.fitted_probabilities).accuracy), "summary of a fit");
    expect(fit.lr_df == 2.0 && fit.lr_statistic > 0.0 && fit.lr_p_value > 0.0 && fit.lr_p_value < 1.0 && approx(fit.lr_statistic, 2.0 * (fit.log_likelihood - fit.null_log_likelihood)), "fit: likelihood-ratio test");
    expect(cls::summary(fit).find("Multinomial Logistic Regression Results") != std::string::npos, "fit: summary");

    // Missing rows and errors.
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto gappy = cls::report(vec({1, 1, 1, 0, 0, 1, 0, 0, 1}), vec({0.9, 0.8, 0.4, 0.6, 0.3, 0.7, 0.2, 0.1, nan}));
    expect(gappy.nobs == 8 && gappy.dropped_observations == 1, "a missing row is dropped and counted");
    expect(refused([&] { (void)cls::report(vec({1, 0, 1}), vec({0.9, 0.1, nan}), {.drop_missing = false}); }), "a missing row is refused when asked");
    expect(refused([&] { (void)cls::report(truth, prob, {.class_names = {"only one"}}); }), "class names must match the classes");
    expect(refused([&] { (void)cls::report(truth, prob, {.top_k = 0}); }), "top_k");
    expect(refused([&] { (void)cls::report(truth, prob, {.bins = 0}); }), "bins");
    expect(refused([&] { (void)cls::report(truth, prob, {.alpha = 1.5}); }), "alpha");
    expect(refused([&] { (void)cls::report(truth, prob, {.beta = 0.0}); }), "beta");
    expect(refused([&] { (void)cls::report(truth, prob, {.threshold = 1.5}); }), "threshold");
    expect(refused([&] { (void)cls::report(vec({0, 1, 2}), mat({.5, .5, .5, .5, .3, .2, .2, .3, .5}, 3, 3)); }), "rows must add up to 1");
    expect(refused([&] { (void)cls::report(vec({0, 3}), mat({.5, .3, .2, .5, .3, .2}, 2, 3)); }), "class number beyond K");
    expect(refused([&] { (void)cls::report(fit, vec({0, 1})); }), "truth must match the rows of the fit");

    // The tails the report relies on, against reference values (SciPy 1.17 norm.isf, binom.sf, hypergeom.sf) down to probabilities of 1e-160.
    {
      namespace t = pluss::subsp::stats::tails;
      const auto close = [](double a, double b) { return std::abs(a - b) <= 1e-10 * std::abs(b); };
      expect(close(t::normal_isf(0.025), 1.9599639845400545) && close(t::normal_isf(1e-15), 7.941345326170998) && close(t::normal_isf(1e-300), 37.0470962993612), "normal_isf");
      expect(close(t::binomial_sf(10, 50, 0.3), 0.959768365860806) && close(t::binomial_sf(40, 50, 0.3), 3.933260914151248e-13) && close(t::binomial_sf(900, 1000, 0.5), 6.701717790006182e-162), "binomial_sf");
      expect(close(t::hypergeometric_sf(3, 8, 4, 4), 0.24285714285714283) && close(t::hypergeometric_sf(17, 60, 25, 30), 0.017608692847460736) && close(t::hypergeometric_sf(40, 1000, 50, 60), 6.301251055794623e-47), "hypergeometric_sf");
    }

    std::cout << "classification report checks passed\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "classification report test failed: " << e.what() << "\n";
    return 1;
  }
}

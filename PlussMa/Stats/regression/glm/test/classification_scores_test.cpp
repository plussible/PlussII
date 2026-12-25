// Scores of a yes-or-no model against numbers worked out by hand: eight rows with three true positives, one false negative, one false
// positive and three true negatives at the threshold 0.5.
#include <pluss/ma.h>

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
bool approx(double a, double b, double tol = 1e-9) { return std::abs(a - b) <= tol; }

Series vec(const std::vector<double>& data) {
  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  return pluss::make_series(data, {static_cast<std::int64_t>(data.size())}, cfg);
}
std::vector<double> items(const Series& s) { return s.to(ScalarType::Float64).items<double>(); }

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
    const auto score = cls::binary_score(truth, prob);
    expect(score.nobs == 8 && score.positives == 4 && score.negatives == 4, "row counts");
    expect(score.true_positives == 3 && score.false_negatives == 1 && score.false_positives == 1 && score.true_negatives == 3, "confusion matrix");
    expect(approx(score.accuracy, 0.75) && approx(score.precision, 0.75) && approx(score.recall, 0.75) &&
               approx(score.specificity, 0.75) && approx(score.f1, 0.75) && approx(score.balanced_accuracy, 0.75),
           "rates at the default threshold");
    expect(approx(score.auc, 15.0 / 16.0), "AUC counts 15 of the 16 positive-negative pairs");
    expect(approx(score.brier, 0.125), "Brier score");
    expect(approx(score.log_loss, 0.4003674, 1e-6), "log loss");
    expect(approx(score.ks, 0.75), "KS is the largest gap between the true and false positive rates");
    const auto fpr = items(score.roc_fpr), tpr = items(score.roc_tpr), thr = items(score.roc_thresholds);
    expect(fpr.size() == 9 && approx(fpr.front(), 0.0) && approx(tpr.front(), 0.0) && approx(fpr.back(), 1.0) && approx(tpr.back(), 1.0),
           "the ROC curve runs from (0, 0) to (1, 1) with one point for each probability");
    expect(std::isinf(thr.front()) && approx(thr[1], 0.9) && approx(thr.back(), 0.1), "ROC thresholds fall from the strictest");

    // A looser threshold predicts more positives: at 0.35 the row at 0.4 is found and the rows at 0.6 stays a false positive.
    const auto loose = cls::binary_score(truth, prob, {.threshold = 0.35});
    expect(loose.true_positives == 4 && loose.false_positives == 1 && loose.false_negatives == 0 && approx(loose.recall, 1.0), "threshold 0.35");
    expect(approx(loose.auc, score.auc), "the AUC does not depend on the threshold");

    // A tie between a positive and a negative is half a win.
    expect(approx(cls::binary_score(vec({1, 0}), vec({0.5, 0.5})).auc, 0.5), "tied probabilities give an AUC of one half");
    // One class only: the ratios that need the other class are not numbers.
    const auto lone = cls::binary_score(vec({1, 1}), vec({0.9, 0.2}));
    expect(std::isnan(lone.auc) && std::isnan(lone.specificity) && approx(lone.recall, 0.5), "a single class leaves AUC and specificity undefined");

    // A missing row is left out and counted; with drop_missing off it is an error.
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto gappy = cls::binary_score(vec({1, 1, 1, 0, 0, 1, 0, 0, 1}), vec({0.9, 0.8, 0.4, 0.6, 0.3, 0.7, 0.2, 0.1, nan}));
    expect(gappy.nobs == 8 && gappy.dropped_observations == 1 && approx(gappy.auc, score.auc), "a missing row is dropped and counted");
    expect(refused([&] { (void)cls::binary_score(vec({1, 0, 1}), vec({0.9, 0.1, nan}), {.drop_missing = false}); }), "a missing row is refused when asked");

    // Classify.
    const auto classes = items(cls::classify(vec({0.9, 0.5, 0.49, nan})));
    expect(classes[0] == 1.0 && classes[1] == 1.0 && classes[2] == 0.0 && std::isnan(classes[3]), "classify uses probability >= threshold");

    // Errors.
    expect(refused([&] { (void)cls::binary_score(vec({1, 2}), vec({0.5, 0.5})); }), "truth must be 0 or 1");
    expect(refused([&] { (void)cls::binary_score(vec({1, 0}), vec({1.5, 0.5})); }), "probability must be at most 1");
    expect(refused([&] { (void)cls::binary_score(vec({1, 0}), vec({0.5})); }), "lengths must match");
    expect(refused([&] { (void)cls::binary_score(vec({1, 0}), vec({0.5, 0.5}), {.threshold = 1.5}); }), "threshold must be within 0 and 1");
    expect(refused([&] { (void)cls::binary_score(vec({nan}), vec({nan})); }), "no complete rows is an error");

    // Three classes, six rows worked by hand. The predicted classes are 0, 1, 1, 2, 2, 2 against the actual 0, 0, 1, 1, 2, 2.
    const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
    const auto three = pluss::make_series(std::vector<double>{.7, .2, .1, .4, .5, .1, .2, .6, .2, .3, .3, .4, .1, .2, .7, .2, .1, .7}, {6, 3}, cfg);
    const auto actual = vec({0, 0, 1, 1, 2, 2});
    const auto multi = cls::multiclass_score(actual, three);
    expect(multi.nobs == 6 && multi.classes == 3 && multi.dropped_observations == 0, "multi-class row counts");
    const auto cm = items(multi.confusion.reshape({-1}));
    const std::vector<double> want_cm{1, 1, 0, 0, 1, 1, 0, 0, 2};
    for (std::size_t i = 0; i < 9; ++i) expect(cm[i] == want_cm[i], "multi-class confusion matrix");
    expect(approx(multi.accuracy, 4.0 / 6.0) && approx(multi.micro_f1, multi.accuracy) && approx(multi.micro_precision, multi.accuracy) &&
               approx(multi.micro_recall, multi.accuracy),
           "accuracy and the micro averages are the share of rows right");
    const auto prec = items(multi.precision), rec = items(multi.recall), f1 = items(multi.f1), sup = items(multi.support);
    expect(approx(prec[0], 1.0) && approx(prec[1], 0.5) && approx(prec[2], 2.0 / 3.0), "per-class precision");
    expect(approx(rec[0], 0.5) && approx(rec[1], 0.5) && approx(rec[2], 1.0), "per-class recall");
    expect(approx(f1[0], 2.0 / 3.0) && approx(f1[1], 0.5) && approx(f1[2], 0.8), "per-class F1");
    expect(sup[0] == 2 && sup[1] == 2 && sup[2] == 2, "support");
    expect(approx(multi.macro_precision, (1.0 + 0.5 + 2.0 / 3.0) / 3.0) && approx(multi.macro_recall, 2.0 / 3.0) &&
               approx(multi.macro_f1, (2.0 / 3.0 + 0.5 + 0.8) / 3.0),
           "macro averages");
    expect(approx(multi.weighted_precision, multi.macro_precision) && approx(multi.weighted_f1, multi.macro_f1), "equal support makes weighted equal macro");
    expect(approx(multi.balanced_accuracy, multi.macro_recall), "balanced accuracy is the macro recall");
    expect(approx(multi.log_loss, 0.6168523, 1e-6), "multi-class log loss");
    expect(approx(multi.brier, 2.02 / 6.0), "multi-class Brier score");
    const auto aucs = items(multi.auc);
    expect(approx(aucs[0], 1.0) && approx(aucs[1], 0.875) && approx(aucs[2], 1.0) && approx(multi.macro_auc, (1.0 + 0.875 + 1.0) / 3.0), "one-against-rest AUC");
    // Unequal support: the weighted average follows the rows of each class.
    const auto skew = cls::multiclass_score(vec({0, 0, 0, 1}), pluss::make_series(std::vector<double>{.9, .1, .8, .2, .4, .6, .3, .7}, {4, 2}, cfg));
    expect(approx(skew.weighted_recall, (2.0 / 3.0 * 3.0 + 1.0 * 1.0) / 4.0) && approx(skew.macro_recall, (2.0 / 3.0 + 1.0) / 2.0), "weighted against macro recall");
    const auto picked = items(cls::predict(three));
    expect(picked[0] == 0 && picked[1] == 1 && picked[2] == 1 && picked[3] == 2 && picked[5] == 2, "predict takes the largest probability");
    const auto tie = items(cls::predict(pluss::make_series(std::vector<double>{.5, .5, nan, .2, .8, .0, 0, 1}, {2, 4}, cfg)));
    expect(std::isnan(tie[0]) && tie[1] == 3, "predict leaves a row with a missing value missing");
    const auto gappy3 = cls::multiclass_score(vec({0, 1, 2, 0}), pluss::make_series(std::vector<double>{.7, .2, .1, .4, .5, .1, .2, .6, .2, nan, nan, nan}, {4, 3}, cfg));
    expect(gappy3.nobs == 3 && gappy3.dropped_observations == 1, "multi-class drops a missing row");
    expect(refused([&] { (void)cls::multiclass_score(vec({0, 3}), pluss::make_series(std::vector<double>{.5, .3, .2, .5, .3, .2}, {2, 3}, cfg)); }), "class number beyond K");
    expect(refused([&] { (void)cls::multiclass_score(vec({0, 1}), pluss::make_series(std::vector<double>{.5, .3, .1, .5, .3, .2}, {2, 3}, cfg)); }), "row must add up to 1");
    expect(refused([&] { (void)cls::multiclass_score(vec({0, 1}), vec({0.5, 0.5})); }), "probability must be a matrix");
    expect(refused([&] { (void)cls::multiclass_score(vec({0}), pluss::make_series(std::vector<double>{.5, .3, .2, .5, .3, .2}, {2, 3}, cfg)); }), "row counts must match");

    std::cout << "classification score checks passed\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "classification score test failed: " << e.what() << "\n";
    return 1;
  }
}

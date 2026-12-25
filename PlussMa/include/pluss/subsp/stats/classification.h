#pragma once

#include "pluss/codem/codem.h"

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

// Scoring of a classification model: how well predicted probabilities agree with what happened. It scores predictions that already exist,
// from any source, and fits nothing; the logistic model of `regression::glm_fit` is the usual source of the probabilities of a yes-or-no
// outcome.
namespace pluss::subsp::stats::classification {

struct ScoreOptions {
  // A row is predicted positive when its probability is at least this value.
  double threshold = 0.5;
  // Rows whose truth or probability is NaN are left out and counted in `dropped_observations`; false makes such a row an error.
  bool drop_missing = true;
};

struct BinaryScore {
  std::int64_t nobs = 0;                  // rows scored
  std::int64_t dropped_observations = 0;  // rows left out for a missing value
  std::int64_t positives = 0;             // rows whose truth is 1
  std::int64_t negatives = 0;             // rows whose truth is 0
  double threshold = 0.5;

  std::int64_t true_positives = 0, false_positives = 0, true_negatives = 0, false_negatives = 0;
  double accuracy = 0.0;
  double precision = 0.0;           // true positives over predicted positives; NaN when nothing is predicted positive
  double recall = 0.0;              // true positives over actual positives; NaN when there are no positives
  double specificity = 0.0;         // true negatives over actual negatives; NaN when there are no negatives
  double f1 = 0.0;                  // harmonic mean of precision and recall, 2TP / (2TP + FP + FN)
  double balanced_accuracy = 0.0;   // mean of recall and specificity
  double log_loss = 0.0;            // mean negative log-likelihood of the truth under the probabilities
  double brier = 0.0;               // mean squared difference between probability and truth
  double auc = 0.0;                 // area under the ROC curve: the chance a positive row scores above a negative one, ties counting half
  double ks = 0.0;                  // largest gap between the true and false positive rates along the ROC curve

  // The ROC curve, from the strictest threshold (0, 0) to the loosest (1, 1), one point for each distinct probability.
  pluss::codem::Series roc_thresholds = pluss::series::undefined();
  pluss::codem::Series roc_fpr = pluss::series::undefined();
  pluss::codem::Series roc_tpr = pluss::series::undefined();
};

// `truth` holds 0 or 1, `probability` holds values in [0, 1]; both have one entry for each row. A value outside those ranges, a different
// length, or a threshold outside [0, 1] raises pluss::Error.
BinaryScore binary_score(const pluss::codem::Series& truth, const pluss::codem::Series& probability, const ScoreOptions& options = {});

// 1 where the probability is at least the threshold and 0 elsewhere (NaN stays NaN), as a Float64 Series of the same shape.
pluss::codem::Series classify(const pluss::codem::Series& probability, double threshold = 0.5);

// Several classes. The classes are numbered 0 to K - 1 and a row is predicted as the class with the largest probability.
struct MulticlassOptions {
  // Rows whose truth or any probability is NaN are left out and counted in `dropped_observations`; false makes such a row an error.
  bool drop_missing = true;
};

struct MulticlassScore {
  std::int64_t nobs = 0;                  // rows scored
  std::int64_t dropped_observations = 0;  // rows left out for a missing value
  std::int64_t classes = 0;               // K

  pluss::codem::Series confusion = pluss::series::undefined();  // [K, K]: row = actual class, column = predicted class
  pluss::codem::Series support = pluss::series::undefined();    // [K]: rows of each actual class
  pluss::codem::Series precision = pluss::series::undefined();  // [K]: per class, NaN when the class is never predicted
  pluss::codem::Series recall = pluss::series::undefined();     // [K]: per class, NaN when the class never occurs
  pluss::codem::Series f1 = pluss::series::undefined();         // [K]
  pluss::codem::Series auc = pluss::series::undefined();        // [K]: one class against the rest, NaN when the class is absent or the only one

  double accuracy = 0.0;
  double balanced_accuracy = 0.0;   // the macro recall
  // Averages over classes. Macro: each class counts once. Weighted: each class counts by its rows. Micro: every row counts once, and
  // because each row has one actual and one predicted class all three micro values equal the accuracy.
  double macro_precision = 0.0, macro_recall = 0.0, macro_f1 = 0.0;
  double weighted_precision = 0.0, weighted_recall = 0.0, weighted_f1 = 0.0;
  double micro_precision = 0.0, micro_recall = 0.0, micro_f1 = 0.0;
  double log_loss = 0.0;            // mean negative log of the probability given to the actual class
  double brier = 0.0;               // mean over rows of the summed squared difference between each probability and the 0/1 indicator
  double macro_auc = 0.0;           // mean of the one-against-rest AUC over the classes that have one
};

// `truth` holds the class number 0 to K - 1 of each row, `probability` is [rows, K] with each row adding up to 1. A value outside those
// ranges, fewer than two classes or a different number of rows raises pluss::Error.
MulticlassScore multiclass_score(const pluss::codem::Series& truth, const pluss::codem::Series& probability, const MulticlassOptions& options = {});

// The class number of the largest probability in each row of a [rows, K] Series (the lowest number wins a tie; a row with a NaN is NaN),
// as a Float64 Series of length rows.
pluss::codem::Series predict(const pluss::codem::Series& probability);

// Multinomial logistic regression: a model of several classes fitted at once. Class 0 is the reference; each other class k has a
// coefficient vector b_k, the log-odds of class k against class 0 are x . b_k, and the probability of class k is exp(x . b_k) divided by
// the sum of exp(x . b_j) over every class, with b_0 = 0.
struct MultinomialOptions {
  double alpha = 0.05;                // the confidence intervals have coverage 1 - alpha
  bool add_intercept = true;
  bool drop_missing = true;           // rows with a missing class or predictor are left out and counted; false makes such a row an error
  std::int64_t max_iter = 100;        // Newton steps before the fit stops without converging
  double tol = 1e-8;                  // converged when no coefficient moves by more than this in a step
  std::string response_name = "y";
  std::vector<std::string> predictor_names{};
};

struct MultinomialFitResult {
  std::int64_t nobs = 0;                  // rows fitted
  std::int64_t dropped_observations = 0;  // rows left out for a missing value
  std::int64_t classes = 0;               // K
  std::vector<std::string> coefficient_names;   // the columns of the coefficient matrices: "const" first, then the predictors

  // [K - 1, terms]: row k - 1 is the coefficient vector of class k against class 0.
  pluss::codem::Series coefficients = pluss::series::undefined();
  pluss::codem::Series std_errors = pluss::series::undefined();
  pluss::codem::Series z_values = pluss::series::undefined();
  pluss::codem::Series p_values = pluss::series::undefined();
  pluss::codem::Series conf_lower = pluss::series::undefined();
  pluss::codem::Series conf_upper = pluss::series::undefined();
  pluss::codem::Series fitted_probabilities = pluss::series::undefined();   // [nobs, K]

  double log_likelihood = 0.0;
  double null_log_likelihood = 0.0;   // of the model with only the class shares
  double pseudo_rsquared = 0.0;       // McFadden: 1 - log_likelihood / null_log_likelihood
  double lr_statistic = 0.0;          // likelihood-ratio test of all the slopes at once against the class shares: 2 (log_likelihood - null)
  double lr_df = 0.0;                 // (K - 1) times the number of predictors
  double lr_p_value = 0.0;            // from the chi-square distribution on lr_df
  double aic = 0.0;
  double bic = 0.0;
  std::int64_t iterations = 0;
  bool converged = false;
};

// `y` holds the class number 0 to K - 1 of each row and every class must occur; `x` is [n] for one predictor or [n, p]. Raises
// pluss::Error for a class number out of range, fewer than two classes, a class with no rows, too few rows, collinear predictors,
// and a missing value when `drop_missing` is false. Complete separation of the classes does not converge: `converged` is false and the
// coefficients are large.
MultinomialFitResult multinomial_fit(const pluss::codem::Series& y, const pluss::codem::Series& x, const MultinomialOptions& options = {});

// The fit as text: the class shares test, the measures of fit, and for each class against class 0 the table of coefficients with their
// standard errors, z, p-values and intervals.
std::string summary(const MultinomialFitResult& fit);

// The probabilities of each class, [rows, K], for new predictor rows of the same width as at the fit.
pluss::codem::Series multinomial_predict(const MultinomialFitResult& fit, const pluss::codem::Series& x);

// The full report of a classification model: every rate that can be read from the confusion matrix, for each class and averaged,
// the scores of the probabilities, the uncertainty of the main rates and the calibration of the probabilities. It is computed from the
// classes and the probabilities of every class; with two classes a row is predicted 1 when its probability reaches the threshold, with
// more it is predicted as the class of the largest probability.
struct ReportOptions {
  double threshold = 0.5;           // two classes only
  std::int64_t top_k = 2;           // a row is a top-k hit when fewer than k classes have a larger probability than its actual class
  std::int64_t bins = 10;           // equal-width bins of the confidence for the calibration table
  double alpha = 0.05;              // the Wilson intervals have coverage 1 - alpha
  double beta = 1.0;                // F-beta weights recall beta times as much as precision
  bool drop_missing = true;
  std::vector<std::string> class_names{};   // one for each class; empty means "0", "1", ...
};

// A rate averaged over the classes.
struct ClassAverages {
  double precision = 0.0, recall = 0.0, f1 = 0.0, specificity = 0.0, jaccard = 0.0, geometric_mean = 0.0;
};

// A hypothesis test: the statistic, its degrees of freedom (NaN when it has none) and the p-value.
struct TestResult {
  double statistic = 0.0, df = 0.0, p_value = 0.0;
};

struct ClassReport {
  std::int64_t nobs = 0, dropped_observations = 0, classes = 0;
  double threshold = 0.5;                  // NaN with more than two classes
  std::vector<std::string> class_names;

  pluss::codem::Series confusion = pluss::series::undefined();   // [K, K]: row = actual class, column = predicted class

  // Per class, one against the rest: every Series is [K].
  pluss::codem::Series support = pluss::series::undefined();            // rows of the class
  pluss::codem::Series predicted = pluss::series::undefined();          // rows predicted as the class
  pluss::codem::Series prevalence = pluss::series::undefined();         // support / nobs
  pluss::codem::Series precision = pluss::series::undefined();          // positive predictive value
  pluss::codem::Series recall = pluss::series::undefined();             // sensitivity, true positive rate
  pluss::codem::Series specificity = pluss::series::undefined();        // true negative rate
  pluss::codem::Series npv = pluss::series::undefined();                // negative predictive value
  pluss::codem::Series fpr = pluss::series::undefined();                // false positive rate, 1 - specificity
  pluss::codem::Series fnr = pluss::series::undefined();                // false negative rate, 1 - recall
  pluss::codem::Series fdr = pluss::series::undefined();                // false discovery rate, 1 - precision
  pluss::codem::Series for_rate = pluss::series::undefined();           // false omission rate, 1 - npv
  pluss::codem::Series f1 = pluss::series::undefined();
  pluss::codem::Series fbeta = pluss::series::undefined();              // with ReportOptions::beta
  pluss::codem::Series jaccard = pluss::series::undefined();            // TP / (TP + FP + FN)
  pluss::codem::Series class_balanced_accuracy = pluss::series::undefined();  // mean of recall and specificity
  pluss::codem::Series geometric_mean = pluss::series::undefined();     // sqrt(recall * specificity)
  pluss::codem::Series informedness = pluss::series::undefined();       // Youden's J: recall + specificity - 1
  pluss::codem::Series markedness = pluss::series::undefined();         // precision + npv - 1
  pluss::codem::Series class_mcc = pluss::series::undefined();          // Matthews correlation of the class against the rest
  pluss::codem::Series lr_positive = pluss::series::undefined();        // recall / fpr
  pluss::codem::Series lr_negative = pluss::series::undefined();        // fnr / specificity
  pluss::codem::Series odds_ratio = pluss::series::undefined();         // diagnostic odds ratio, lr_positive / lr_negative
  pluss::codem::Series recall_lower = pluss::series::undefined();       // Wilson interval of the recall
  pluss::codem::Series recall_upper = pluss::series::undefined();
  pluss::codem::Series precision_lower = pluss::series::undefined();    // Wilson interval of the precision
  pluss::codem::Series precision_upper = pluss::series::undefined();
  pluss::codem::Series auc = pluss::series::undefined();                // the class against the rest, from its probability
  pluss::codem::Series gini = pluss::series::undefined();               // 2 auc - 1
  pluss::codem::Series average_precision = pluss::series::undefined();  // area under the precision-recall curve of the class
  pluss::codem::Series ks = pluss::series::undefined();                 // largest gap between the true and false positive rates
  pluss::codem::Series class_brier = pluss::series::undefined();        // mean squared difference of its probability from the 0/1 indicator
  pluss::codem::Series class_log_loss = pluss::series::undefined();     // mean negative log of its probability over the rows of the class
  pluss::codem::Series fisher_p_value = pluss::series::undefined();     // one-sided exact test that the class is found better than chance

  // Overall.
  double accuracy = 0.0, accuracy_lower = 0.0, accuracy_upper = 0.0;   // with the Wilson interval
  double error_rate = 0.0;
  double balanced_accuracy = 0.0;      // the macro recall
  double no_information_rate = 0.0;    // the share of the largest class: the accuracy of always answering it
  double accuracy_p_value = 0.0;       // one-sided binomial test that the accuracy exceeds the no-information rate
  double mcc = 0.0;                    // multiclass Matthews correlation (Gorodkin)
  double kappa = 0.0;                  // Cohen's kappa
  double kappa_quadratic = 0.0;        // weighted by squared distance between class numbers, for ordered classes
  double top_k_accuracy = 0.0;
  double kappa_std_error = 0.0, kappa_lower = 0.0, kappa_upper = 0.0;   // the interval has coverage 1 - alpha
  double kappa_z = 0.0, kappa_p_value = 0.0;                          // test that kappa is 0 (agreement no better than chance), two-sided
  TestResult independence;   // Pearson chi-square: predicted class independent of actual class
  TestResult symmetry;       // McNemar (two classes, continuity corrected) or Bowker (more): errors are as likely each way between a pair
  TestResult calibration;    // Hosmer-Lemeshow style: the confidence of each bin equals its accuracy
  double log_loss = 0.0;
  double brier = 0.0;                  // mean summed squared error over the classes; with two classes, that of the probability of class 1 alone
  double macro_auc = 0.0;              // mean of the one-against-rest AUC
  double hand_till_auc = 0.0;          // mean over pairs of classes of the AUC separating the two
  double macro_average_precision = 0.0;
  double expected_calibration_error = 0.0;   // bin-weighted mean of |accuracy - confidence|
  double max_calibration_error = 0.0;        // largest |accuracy - confidence| of a bin

  ClassAverages macro, weighted, micro;

  // Calibration: the confidence of a row is the probability of the class it is predicted as. [bins]; an empty bin has count 0 and NaN.
  pluss::codem::Series bin_count = pluss::series::undefined();
  pluss::codem::Series bin_confidence = pluss::series::undefined();
  pluss::codem::Series bin_accuracy = pluss::series::undefined();

  // Two classes only (NaN otherwise): the thresholds that would have scored best on these rows, and what they score.
  double youden_threshold = 0.0, youden_value = 0.0;       // maximises recall + specificity - 1
  double best_f1_threshold = 0.0, best_f1_value = 0.0;     // maximises the F1 of class 1
};

// `truth` is the class number 0 to K - 1 of each row; `probability` is [n, K] with rows adding up to 1, or [n] for two classes (the
// probability of class 1). Raises pluss::Error for a value out of range, a threshold, alpha, bins, top_k or beta out of range, a
// number of class names other than K, and no complete rows.
ClassReport report(const pluss::codem::Series& truth, const pluss::codem::Series& probability, const ReportOptions& options = {});

// The report of a fitted multinomial model on the rows it was fitted on. `truth` holds the classes of the rows the fit used, in order (the
// rows the fit dropped for a missing value are not in it); raises pluss::Error when the numbers of rows differ.
ClassReport report(const MultinomialFitResult& fit, const pluss::codem::Series& truth, const ReportOptions& options = {});

// The summary of a classification model as a table of text, like the summary of a regression: the overall scores, the rates of each
// class in tables, the averages, the hypothesis tests, the confusion matrix as counts and as shares of each actual class, the calibration
// table and, for two classes, the best thresholds. The three forms take what `report` takes, or a report already made.
std::string summary(const pluss::codem::Series& truth, const pluss::codem::Series& probability, const ReportOptions& options = {});
std::string summary(const MultinomialFitResult& fit, const pluss::codem::Series& truth, const ReportOptions& options = {});
std::string summary(const ClassReport& report);

}  // namespace pluss::subsp::stats::classification

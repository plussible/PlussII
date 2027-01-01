#pragma once

// Regression models of one numeric column on others, as plain values with no drawing: the table of coefficients with their
// standard errors and p-values, the statistics of the fit, and the fitted values and residuals row by row. The editor offers
// them as operations; a program can call them on any table. The fitting is the statistics library's; nothing here estimates
// anything itself. Rows with a missing, NaN or infinite value in the response or a predictor are left out of the fit, and
// their fitted value and residual are missing.

#include <table/DataFrame.h>
#include <pluss/subsp/stats/classification.h>
#include <pluss/subsp/stats/regression.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pluss::bi::editor::models {

using Frame = pluss::table::DataFrame;
namespace regression = pluss::subsp::stats::regression;
namespace classification = pluss::subsp::stats::classification;

inline constexpr std::array error_kinds{"Classical", "HC0", "HC1", "HC2", "HC3"};
inline constexpr std::array kinds{"Linear", "Polynomial", "Poisson", "Logistic", "Quantile"};

struct Spec {
  std::string response;
  std::vector<std::string> predictors;
  std::string kind = "Linear";
  std::int64_t degree = 2;   // Polynomial only
  double tau = 0.5;          // Quantile only: 0.5 is the median
  double level = 0.95;       // confidence level of the intervals
  std::string errors = "Classical";   // Linear only: Classical, HC0, HC1, HC2 or HC3 (robust to unequal spread)
};

struct Fit {
  std::vector<std::string> terms;
  std::vector<double> estimate, std_error, statistic, p_value, lower, upper;
  std::string statistic_name;                          // "t" or "z"
  std::vector<std::pair<std::string, double>> stats;   // the fit statistics, in the order they are shown
  std::vector<double> fitted, residual;                // one per row of the table
  std::vector<bool> used;                              // whether the row was in the fit
};

namespace detail {

inline std::vector<double> numbers_of(const Frame& frame, const std::string& column) {
  if (frame.features(column).kind() != pluss::table::ShelfKind::Series)
    throw pluss::Error("Column " + column + " is not numeric");
  return frame.features(column).as_series().to(pluss::ScalarType::Float64).items<double>();
}

inline std::vector<double> present_of(const Frame& frame, const std::string& column) {
  return frame.features(column).notnull().as_series().to(pluss::ScalarType::Float64).items<double>();
}

inline std::vector<double> to_vector(const pluss::Series& series) { return series.to(pluss::ScalarType::Float64).items<double>(); }

inline void check(const Spec& spec) {
  if (spec.predictors.empty()) throw pluss::Error("Choose at least one predictor");
  if (std::find(spec.predictors.begin(), spec.predictors.end(), spec.response) != spec.predictors.end())
    throw pluss::Error("The response cannot also be a predictor");
  if (std::find(kinds.begin(), kinds.end(), spec.kind) == kinds.end()) throw pluss::Error("Unknown model: " + spec.kind);
  if (!(spec.level > 0.0 && spec.level < 1.0)) throw pluss::Error("The confidence level must be between 0 and 1");
  if (std::find(error_kinds.begin(), error_kinds.end(), spec.errors) == error_kinds.end()) throw pluss::Error("Unknown standard errors: " + spec.errors);
  if (spec.errors != "Classical" && spec.kind != "Linear") throw pluss::Error("Robust standard errors are available for the Linear model");
  if (spec.kind == "Quantile" && !(spec.tau > 0.0 && spec.tau < 1.0)) throw pluss::Error("The quantile must be between 0 and 1");
  if (spec.kind == "Polynomial" && spec.degree < 1) throw pluss::Error("The degree must be a positive whole number");
}

// Coefficient table and statistics of any of the result types; each has the same columns under different names.
template <class Result>
inline void collect(Fit& fit, const Result& result, std::string statistic_name, const std::vector<double>& statistic) {
  fit.terms = result.coefficient_names;
  fit.estimate = to_vector(result.coefficients);
  fit.std_error = to_vector(result.std_errors);
  fit.statistic = statistic;
  fit.statistic_name = std::move(statistic_name);
  fit.p_value = to_vector(result.p_values);
  const auto interval = to_vector(result.conf_int.reshape({-1}));   // [k, 2], row major
  for (std::size_t i = 0; i < fit.estimate.size(); ++i) {
    fit.lower.push_back(interval.at(2 * i));
    fit.upper.push_back(interval.at(2 * i + 1));
  }
}

}  // namespace detail

namespace detail {

// The columns a model reads: the response and the predictors as numbers (a text predictor becomes one 0/1 column for each of its
// values but the first in sorted order, which is the reference the coefficients are measured from), and which rows are complete. A
// row whose text is missing is left out like any other missing value.
struct Design {
  std::vector<std::string> expanded;                 // the predictor columns after encoding
  std::vector<std::vector<double>> values;           // values[0] is the response, then one entry for each expanded predictor
  std::vector<bool> used;
  std::size_t rows = 0, kept = 0;
};

inline Design prepare(const Frame& source, const Spec& spec) {
  Frame frame = source;
  Design out;
  for (const auto& name : spec.predictors) {
    if (frame.features(name).kind() == pluss::table::ShelfKind::Series) {
      out.expanded.push_back(name);
      continue;
    }
    const auto before = frame.features();
    pluss::table::EncodeOptions encoding;
    encoding.prefix = name + "=";
    encoding.drop_first = true;
    encoding.sort_levels = true;
    frame = frame.encode(name, pluss::table::EncodeMode::OneHot, encoding);
    for (const auto& added : frame.features())
      if (std::find(before.begin(), before.end(), added) == before.end()) out.expanded.push_back(added);
  }
  out.rows = frame.ncases();
  std::vector<std::string> names{spec.response};
  names.insert(names.end(), out.expanded.begin(), out.expanded.end());
  out.used.assign(out.rows, true);
  for (const auto& name : names) {
    out.values.push_back(numbers_of(frame, name));
    const auto present = present_of(frame, name);
    for (std::size_t i = 0; i < out.rows; ++i)
      if (present[i] < 0.5 || !std::isfinite(out.values.back()[i])) out.used[i] = false;
  }
  out.kept = static_cast<std::size_t>(std::count(out.used.begin(), out.used.end(), true));
  if (out.kept < out.expanded.size() + 2) throw pluss::Error("Too few complete rows to fit the model");
  return out;
}

}  // namespace detail

// Fits the model on the rows of the table that are complete. Raises pluss::Error when a column is missing or not numeric, when a
// choice is out of range, and when the statistics library refuses the data (a response that is not 0 or 1 for a logistic model,
// a negative response for a Poisson model, too few rows).
inline Fit fit(const Frame& source, const Spec& spec) {
  detail::check(spec);
  const auto design = detail::prepare(source, spec);
  const auto& expanded = design.expanded;
  const auto& values = design.values;
  const auto& used = design.used;
  const std::size_t rows = design.rows, kept = design.kept;

  const std::size_t k = expanded.size();
  std::vector<double> y, x;
  y.reserve(kept);
  x.reserve(kept * k);
  for (std::size_t i = 0; i < rows; ++i) {
    if (!used[i]) continue;
    y.push_back(values[0][i]);
    for (std::size_t j = 0; j < k; ++j) x.push_back(values[j + 1][i]);
  }
  const auto response = pluss::make_series(y);
  const auto matrix = pluss::make_series(x, {static_cast<std::int64_t>(kept), static_cast<std::int64_t>(k)});
  const double alpha = 1.0 - spec.level;

  Fit out;
  out.used = used;
  pluss::Series fitted;
  const auto note = [&](const char* label, double value) { out.stats.emplace_back(label, value); };
  note("Rows used", static_cast<double>(kept));
  note("Rows left out", static_cast<double>(rows - kept));

  if (spec.kind == "Linear" || spec.kind == "Polynomial") {
    regression::OLSFitResult result;
    if (spec.kind == "Linear") {
      regression::OLSOptions options;
      options.alpha = alpha;
      options.response_name = spec.response;
      options.predictor_names = expanded;
      const auto at = std::find(error_kinds.begin(), error_kinds.end(), spec.errors) - error_kinds.begin();
      options.covariance = static_cast<regression::OLSCovarianceType>(at);   // the enum runs in the same order
      result = regression::ols_fit(response, matrix, options);
    } else {
      regression::PolyOptions options;
      options.degree = spec.degree;
      options.alpha = alpha;
      options.response_name = spec.response;
      options.predictor_names = expanded;
      result = regression::poly_fit(response, matrix, options).ols;
    }
    detail::collect(out, result, "t", detail::to_vector(result.t_values));
    fitted = result.fitted_values;
    note("R squared", result.rsquared);
    note("Adjusted R squared", result.adj_rsquared);
    note("Residual standard error", result.rmse);
    note("F statistic", result.f_stat);
    note("F p-value", result.f_pvalue);
    note("Log-likelihood", result.log_likelihood);
    note("AIC", result.aic);
    note("BIC", result.bic);
    note("Durbin-Watson", result.durbin_watson);
  } else if (spec.kind == "Poisson" || spec.kind == "Logistic") {
    regression::GLMOptions options;
    options.family = spec.kind == "Poisson" ? regression::GLMFamily::Poisson : regression::GLMFamily::Binomial;
    options.alpha = alpha;
    options.response_name = spec.response;
    options.predictor_names = expanded;
    const auto result = regression::glm_fit(response, matrix, options);
    detail::collect(out, result, "z", detail::to_vector(result.z_values));
    fitted = result.fitted_values;
    note("Deviance", result.deviance);
    note("Null deviance", result.null_deviance);
    note("Pseudo R squared", result.pseudo_rsquared);
    note("Log-likelihood", result.log_likelihood);
    note("AIC", result.aic);
    note("BIC", result.bic);
    note("Iterations", static_cast<double>(result.iterations));
    note("Converged", result.converged ? 1.0 : 0.0);
  } else {
    regression::QuantileOptions options;
    options.tau = spec.tau;
    options.alpha = alpha;
    options.response_name = spec.response;
    options.predictor_names = expanded;
    const auto result = regression::quantile_fit(response, matrix, options);
    detail::collect(out, result, "t", detail::to_vector(result.t_values));
    fitted = result.fitted_values;
    note("Quantile", result.tau);
    note("Pseudo R squared", result.pseudo_rsquared);
    note("Objective", result.objective);
    note("Iterations", static_cast<double>(result.iterations));
    note("Converged", result.converged ? 1.0 : 0.0);
  }

  const auto predicted = detail::to_vector(fitted);
  const double nothing = std::numeric_limits<double>::quiet_NaN();
  out.fitted.assign(rows, nothing);
  out.residual.assign(rows, nothing);
  std::size_t at = 0;
  for (std::size_t i = 0; i < rows; ++i) {
    if (!used[i]) continue;
    out.fitted[i] = predicted.at(at);
    out.residual[i] = values[0][i] - predicted.at(at);
    ++at;
  }
  return out;
}

// The coefficients, one row for each term.
inline Frame coefficients(const Fit& fit) {
  return Frame({{"Term", pluss::table::Shelf(pluss::make_note(fit.terms))},
                {"Estimate", pluss::table::Shelf(pluss::make_series(fit.estimate))},
                {"Std error", pluss::table::Shelf(pluss::make_series(fit.std_error))},
                {fit.statistic_name == "z" ? "z" : "t", pluss::table::Shelf(pluss::make_series(fit.statistic))},
                {"P value", pluss::table::Shelf(pluss::make_series(fit.p_value))},
                {"Lower", pluss::table::Shelf(pluss::make_series(fit.lower))},
                {"Upper", pluss::table::Shelf(pluss::make_series(fit.upper))}});
}

// The statistics of the fit, one row for each.
inline Frame statistics(const Fit& fit) {
  std::vector<std::string> names;
  std::vector<double> values;
  for (const auto& [name, value] : fit.stats) {
    names.push_back(name);
    values.push_back(value);
  }
  return Frame({{"Statistic", pluss::table::Shelf(pluss::make_note(names))}, {"Value", pluss::table::Shelf(pluss::make_series(values))}});
}

// A per-row column; a row that was not in the fit is a missing value, not NaN.
inline pluss::table::Shelf column(const std::vector<double>& values, const std::vector<bool>& used) {
  std::vector<double> mask(used.size());
  for (std::size_t i = 0; i < used.size(); ++i) mask[i] = used[i] ? 1.0 : 0.0;
  return pluss::table::Shelf(pluss::make_series(values), pluss::make_series(mask).to(pluss::ScalarType::Bool));
}

// A classification model, scored against the column it explains. A response of exactly 0 and 1 is a yes-or-no model: one logistic
// regression, a row predicted 1 at the threshold. Any other response is taken as classes, one for each distinct value: one logistic
// regression of each class against the rest, the probabilities of a row scaled to add up to 1, a row predicted as the class of the
// largest. Rows left out of the fit have a missing probability and class.
struct Scored {
  bool multiclass = false;
  classification::BinaryScore score;         // yes-or-no
  classification::MulticlassScore multi;     // several classes
  classification::ClassReport report;        // the full report, for either kind
  std::vector<std::string> labels;           // the classes, as text, in order
  std::vector<double> values;                // the response value of each class
  std::vector<double> probability, klass;    // one per row of the table; for classes, the probability and value of the predicted class
  std::vector<bool> used;
  // The coefficients, one row for each class (other than the reference) and term; a yes-or-no model has the one class, 1.
  std::vector<std::string> coefficient_class, coefficient_term;
  std::vector<double> estimate, std_error, z_value, p_value, lower, upper;
};

namespace detail {

// A class value as text: a whole number without a decimal point.
inline std::string label_of(double value) {
  if (value == std::floor(value) && std::abs(value) < 1e15) return std::to_string(static_cast<long long>(value));
  std::string text = std::to_string(value);
  while (text.size() > 1 && text.back() == '0') text.pop_back();
  return text;
}

// The most distinct values a response may have and still be read as classes. A column with more is a measurement, not a class.
inline constexpr std::size_t max_classes = 20;

// The parts of the specification a classification model uses: predictors chosen, none of them the response, a confidence level.
inline void check_classes(const Spec& spec) {
  if (spec.predictors.empty()) throw pluss::Error("Choose at least one predictor");
  if (!(spec.level > 0.0 && spec.level < 1.0)) throw pluss::Error("The confidence level must be between 0 and 1");
}

}  // namespace detail

inline Scored classify(const Frame& frame, const Spec& given, double threshold) {
  Spec spec = given;
  spec.kind = "Logistic";
  if (std::find(spec.predictors.begin(), spec.predictors.end(), spec.response) != spec.predictors.end())
    throw pluss::Error("The response cannot also be a predictor");
  const auto truth_all = detail::numbers_of(frame, spec.response);
  const auto present = detail::present_of(frame, spec.response);
  std::vector<double> levels;
  for (std::size_t i = 0; i < truth_all.size(); ++i)
    if (present[i] > 0.5 && std::isfinite(truth_all[i])) levels.push_back(truth_all[i]);
  std::sort(levels.begin(), levels.end());
  levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
  if (levels.size() < 2) throw pluss::Error("The response needs at least two different values to classify");
  if (levels.size() > detail::max_classes)
    throw pluss::Error("The response has " + std::to_string(levels.size()) + " different values; classification needs a column with at most " +
                       std::to_string(detail::max_classes) + " classes");

  Scored out;
  if (levels.size() == 2 && levels[0] == 0.0 && levels[1] == 1.0) {
    const auto model = fit(frame, spec);
    std::vector<double> truth, probability;
    for (std::size_t i = 0; i < model.used.size(); ++i) {
      if (!model.used[i]) continue;
      truth.push_back(truth_all[i]);
      probability.push_back(model.fitted[i]);
    }
    classification::ScoreOptions options;
    options.threshold = threshold;
    out.score = classification::binary_score(pluss::make_series(truth), pluss::make_series(probability), options);
    classification::ReportOptions report_options;
    report_options.threshold = threshold;
    report_options.alpha = 1.0 - spec.level;
    report_options.class_names = {"0", "1"};
    out.report = classification::report(pluss::make_series(truth), pluss::make_series(probability), report_options);
    out.probability = model.fitted;
    out.used = model.used;
    out.klass = detail::to_vector(classification::classify(pluss::make_series(model.fitted), threshold));
    out.labels = {"0", "1"};
    out.values = {0.0, 1.0};
    out.coefficient_term = model.terms;
    out.coefficient_class.assign(model.terms.size(), "1");
    out.estimate = model.estimate;
    out.std_error = model.std_error;
    out.z_value = model.statistic;
    out.p_value = model.p_value;
    out.lower = model.lower;
    out.upper = model.upper;
    return out;
  }

  // Several classes: one multinomial regression of the class number on the predictors.
  detail::check_classes(spec);
  const auto design = detail::prepare(frame, spec);
  const std::size_t rows = truth_all.size(), classes = levels.size();
  const double nothing = std::numeric_limits<double>::quiet_NaN();
  const auto& used = design.used;
  const std::size_t terms = design.expanded.size();
  std::vector<double> truth, predictors;
  std::vector<std::size_t> kept;
  for (std::size_t i = 0; i < rows; ++i) {
    if (!used[i]) continue;
    kept.push_back(i);
    truth.push_back(static_cast<double>(std::lower_bound(levels.begin(), levels.end(), truth_all[i]) - levels.begin()));
    for (std::size_t j = 0; j < terms; ++j) predictors.push_back(design.values[j + 1][i]);
  }
  const auto count = static_cast<std::int64_t>(kept.size());
  classification::MultinomialOptions fit_options;
  fit_options.alpha = 1.0 - spec.level;
  fit_options.predictor_names = design.expanded;
  fit_options.response_name = spec.response;
  const auto model = classification::multinomial_fit(pluss::make_series(truth), pluss::make_series(predictors, {count, static_cast<std::int64_t>(terms)}), fit_options);
  const auto probabilities = model.fitted_probabilities;
  const auto matrix = detail::to_vector(probabilities.reshape({-1}));
  out.multiclass = true;
  out.multi = classification::multiclass_score(pluss::make_series(truth), probabilities);
  out.multi.dropped_observations += static_cast<std::int64_t>(rows - kept.size());
  classification::ReportOptions report_options;
  report_options.alpha = 1.0 - spec.level;
  for (const double v : levels) report_options.class_names.push_back(detail::label_of(v));
  out.report = classification::report(pluss::make_series(truth), probabilities, report_options);
  out.report.dropped_observations += static_cast<std::int64_t>(rows - kept.size());
  const auto picked = detail::to_vector(classification::predict(probabilities));
  out.probability.assign(rows, nothing);
  out.klass.assign(rows, nothing);
  for (std::size_t at = 0; at < kept.size(); ++at) {
    const auto chosen = static_cast<std::size_t>(picked[at]);
    out.klass[kept[at]] = levels[chosen];
    out.probability[kept[at]] = matrix[at * classes + chosen];
  }
  const auto flatten = [](const pluss::Series& series) { return detail::to_vector(series.reshape({-1})); };
  out.estimate = flatten(model.coefficients);
  out.std_error = flatten(model.std_errors);
  out.z_value = flatten(model.z_values);
  out.p_value = flatten(model.p_values);
  out.lower = flatten(model.conf_lower);
  out.upper = flatten(model.conf_upper);
  for (std::size_t k = 1; k < classes; ++k)
    for (const auto& term : model.coefficient_names) {
      out.coefficient_class.push_back(detail::label_of(levels[k]));
      out.coefficient_term.push_back(term);
    }
  out.used = used;
  out.values = levels;
  for (const double v : levels) out.labels.push_back(detail::label_of(v));
  return out;
}

namespace detail {

inline pluss::table::Shelf text_column(const std::vector<std::string>& v) { return pluss::table::Shelf(pluss::make_note(v)); }
inline pluss::table::Shelf number_column(const std::vector<double>& v) { return pluss::table::Shelf(pluss::make_series(v)); }

inline Frame name_value_table(const std::vector<std::pair<std::string, double>>& rows) {
  std::vector<std::string> names;
  std::vector<double> values;
  for (const auto& [name, value] : rows) {
    names.push_back(name);
    values.push_back(value);
  }
  return Frame({{"Statistic", text_column(names)}, {"Value", number_column(values)}});
}

inline double ratio(double numerator, double denominator) {
  return denominator > 0.0 ? numerator / denominator : std::numeric_limits<double>::quiet_NaN();
}

}  // namespace detail

// The scores of the model, one row for each.
inline Frame scores(const Scored& scored) {
  if (scored.multiclass) {
    const auto& m = scored.multi;
    return detail::name_value_table({{"Rows used", static_cast<double>(m.nobs)}, {"Rows left out", static_cast<double>(m.dropped_observations)},
                                     {"Classes", static_cast<double>(m.classes)}, {"Accuracy", m.accuracy},
                                     {"Balanced accuracy", m.balanced_accuracy}, {"Macro precision", m.macro_precision},
                                     {"Macro recall", m.macro_recall}, {"Macro F1", m.macro_f1},
                                     {"Weighted precision", m.weighted_precision}, {"Weighted recall", m.weighted_recall},
                                     {"Weighted F1", m.weighted_f1}, {"Micro precision", m.micro_precision}, {"Micro recall", m.micro_recall},
                                     {"Micro F1", m.micro_f1}, {"Log loss", m.log_loss}, {"Brier score", m.brier},
                                     {"Macro ROC AUC", m.macro_auc}});
  }
  const auto& s = scored.score;
  return detail::name_value_table({{"Rows used", static_cast<double>(s.nobs)}, {"Rows left out", static_cast<double>(s.dropped_observations)},
                                   {"Threshold", s.threshold}, {"Accuracy", s.accuracy}, {"Precision", s.precision}, {"Recall", s.recall},
                                   {"Specificity", s.specificity}, {"F1", s.f1}, {"Balanced accuracy", s.balanced_accuracy},
                                   {"Log loss", s.log_loss}, {"Brier score", s.brier}, {"ROC AUC", s.auc}, {"KS", s.ks}});
}

// Actual against predicted: the rows are the actual classes, the columns the predicted ones.
inline Frame confusion(const Scored& scored) {
  const std::size_t classes = scored.labels.size();
  std::vector<std::vector<double>> cells(classes, std::vector<double>(classes, 0.0));
  if (scored.multiclass) {
    const auto flat = detail::to_vector(scored.multi.confusion.reshape({-1}));
    for (std::size_t r = 0; r < classes; ++r)
      for (std::size_t c = 0; c < classes; ++c) cells[r][c] = flat[r * classes + c];
  } else {
    const auto& s = scored.score;
    cells = {{static_cast<double>(s.true_negatives), static_cast<double>(s.false_positives)},
             {static_cast<double>(s.false_negatives), static_cast<double>(s.true_positives)}};
  }
  std::vector<std::pair<std::string, pluss::table::Shelf>> columns{{"Actual", detail::text_column(scored.labels)}};
  for (std::size_t c = 0; c < classes; ++c) {
    std::vector<double> column(classes);
    for (std::size_t r = 0; r < classes; ++r) column[r] = cells[r][c];
    columns.emplace_back("Predicted " + scored.labels[c], detail::number_column(column));
  }
  return Frame(columns);
}

// Every overall score of the full report, one row for each, with the interval of the accuracy and of kappa.
inline Frame report_scores(const Scored& scored) {
  const auto& r = scored.report;
  std::vector<std::pair<std::string, double>> rows{{"Rows used", static_cast<double>(r.nobs)}, {"Rows left out", static_cast<double>(r.dropped_observations)},
                                                   {"Classes", static_cast<double>(r.classes)}};
  if (!r.class_names.empty() && r.classes == 2) rows.emplace_back("Threshold", r.threshold);
  rows.insert(rows.end(), {{"Accuracy", r.accuracy}, {"Accuracy, lower", r.accuracy_lower}, {"Accuracy, upper", r.accuracy_upper},
                           {"Error rate", r.error_rate}, {"Balanced accuracy", r.balanced_accuracy}, {"No-information rate", r.no_information_rate},
                           {"Top-k accuracy", r.top_k_accuracy}, {"Matthews correlation", r.mcc}, {"Cohen kappa", r.kappa},
                           {"Kappa, lower", r.kappa_lower}, {"Kappa, upper", r.kappa_upper}, {"Kappa std error", r.kappa_std_error},
                           {"Quadratic kappa", r.kappa_quadratic}, {"Log loss", r.log_loss}, {"Brier score", r.brier},
                           {"Macro ROC AUC", r.macro_auc}, {"Hand-Till AUC", r.hand_till_auc}, {"Macro average precision", r.macro_average_precision},
                           {"Expected calibration error", r.expected_calibration_error}, {"Max calibration error", r.max_calibration_error}});
  if (r.classes == 2) rows.insert(rows.end(), {{"Best threshold (Youden)", r.youden_threshold}, {"Best threshold (F1)", r.best_f1_threshold}});
  return detail::name_value_table(rows);
}

// The hypothesis tests of the full report: statistic, degrees of freedom and p-value.
inline Frame report_tests(const Scored& scored) {
  const auto& r = scored.report;
  const double none = std::numeric_limits<double>::quiet_NaN();
  const std::vector<std::string> names{"Accuracy above the no-information rate (binomial)", "Agreement above chance, kappa = 0 (z)",
                                       "Actual and predicted independent (chi-square)",
                                       r.classes == 2 ? "Errors symmetric (McNemar)" : "Errors symmetric (Bowker)",
                                       "Confidence matches accuracy (Hosmer-Lemeshow)"};
  const std::vector<double> statistic{r.accuracy, r.kappa_z, r.independence.statistic, r.symmetry.statistic, r.calibration.statistic};
  const std::vector<double> df{none, none, r.independence.df, r.symmetry.df, r.calibration.df};
  const std::vector<double> p{r.accuracy_p_value, r.kappa_p_value, r.independence.p_value, r.symmetry.p_value, r.calibration.p_value};
  return Frame({{"Test", detail::text_column(names)}, {"Statistic", detail::number_column(statistic)}, {"Degrees of freedom", detail::number_column(df)},
                {"P value", detail::number_column(p)}});
}

// Every rate and score of each class against the rest, one row for each class.
inline Frame report_classes(const Scored& scored) {
  const auto& r = scored.report;
  const auto column = [](const pluss::Series& series) { return detail::number_column(detail::to_vector(series.reshape({-1}))); };
  return Frame({{"Class", detail::text_column(scored.labels)}, {"Rows", column(r.support)}, {"Predicted", column(r.predicted)},
                {"Prevalence", column(r.prevalence)}, {"Precision", column(r.precision)}, {"Recall", column(r.recall)},
                {"Specificity", column(r.specificity)}, {"Negative predictive value", column(r.npv)}, {"False positive rate", column(r.fpr)},
                {"False negative rate", column(r.fnr)}, {"False discovery rate", column(r.fdr)}, {"False omission rate", column(r.for_rate)},
                {"F1", column(r.f1)}, {"F-beta", column(r.fbeta)}, {"Jaccard", column(r.jaccard)},
                {"Balanced accuracy", column(r.class_balanced_accuracy)}, {"Geometric mean", column(r.geometric_mean)},
                {"Informedness", column(r.informedness)}, {"Markedness", column(r.markedness)}, {"Matthews correlation", column(r.class_mcc)},
                {"Likelihood ratio +", column(r.lr_positive)}, {"Likelihood ratio -", column(r.lr_negative)}, {"Odds ratio", column(r.odds_ratio)},
                {"Recall, lower", column(r.recall_lower)}, {"Recall, upper", column(r.recall_upper)},
                {"Precision, lower", column(r.precision_lower)}, {"Precision, upper", column(r.precision_upper)},
                {"ROC AUC", column(r.auc)}, {"Gini", column(r.gini)}, {"Average precision", column(r.average_precision)}, {"KS", column(r.ks)},
                {"Brier score", column(r.class_brier)}, {"Log loss", column(r.class_log_loss)}, {"Exact test P value", column(r.fisher_p_value)}});
}

// The calibration of the confidence in the predicted class: the bins that hold rows, with the share predicted right in each.
inline Frame report_calibration(const Scored& scored) {
  const auto& r = scored.report;
  const auto count = detail::to_vector(r.bin_count), confidence = detail::to_vector(r.bin_confidence), accuracy = detail::to_vector(r.bin_accuracy);
  std::vector<std::string> bin;
  std::vector<double> rows, mean, hit, gap;
  for (std::size_t b = 0; b < count.size(); ++b) {
    if (count[b] <= 0.0) continue;
    const auto edge = [&](double x) { std::string t = std::to_string(x); return t.substr(0, t.find('.') + 3); };
    bin.push_back(edge(static_cast<double>(b) / static_cast<double>(count.size())) + " to " + edge(static_cast<double>(b + 1) / static_cast<double>(count.size())));
    rows.push_back(count[b]);
    mean.push_back(confidence[b]);
    hit.push_back(accuracy[b]);
    gap.push_back(accuracy[b] - confidence[b]);
  }
  return Frame({{"Confidence", detail::text_column(bin)}, {"Rows", detail::number_column(rows)}, {"Mean confidence", detail::number_column(mean)},
                {"Accuracy", detail::number_column(hit)}, {"Gap", detail::number_column(gap)}});
}

// The coefficients of the model, one row for each class and term. Each class is measured against the first class, the reference.
inline Frame class_coefficients(const Scored& scored) {
  return Frame({{"Class", detail::text_column(scored.coefficient_class)}, {"Term", detail::text_column(scored.coefficient_term)},
                {"Estimate", detail::number_column(scored.estimate)}, {"Std error", detail::number_column(scored.std_error)},
                {"z", detail::number_column(scored.z_value)}, {"P value", detail::number_column(scored.p_value)},
                {"Lower", detail::number_column(scored.lower)}, {"Upper", detail::number_column(scored.upper)}});
}

// One row for each class: its rows, and how well it is found and kept apart from the rest.
inline Frame by_class(const Scored& scored) {
  std::vector<double> rows, precision, recall, f1, auc;
  if (scored.multiclass) {
    rows = detail::to_vector(scored.multi.support);
    precision = detail::to_vector(scored.multi.precision);
    recall = detail::to_vector(scored.multi.recall);
    f1 = detail::to_vector(scored.multi.f1);
    auc = detail::to_vector(scored.multi.auc);
  } else {
    const auto& s = scored.score;
    const double tp = static_cast<double>(s.true_positives), fp = static_cast<double>(s.false_positives),
                 tn = static_cast<double>(s.true_negatives), fn = static_cast<double>(s.false_negatives);
    rows = {static_cast<double>(s.negatives), static_cast<double>(s.positives)};
    precision = {detail::ratio(tn, tn + fn), detail::ratio(tp, tp + fp)};
    recall = {detail::ratio(tn, tn + fp), detail::ratio(tp, tp + fn)};
    f1 = {detail::ratio(2.0 * tn, 2.0 * tn + fn + fp), detail::ratio(2.0 * tp, 2.0 * tp + fp + fn)};
    auc = {s.auc, s.auc};
  }
  return Frame({{"Class", detail::text_column(scored.labels)}, {"Rows", detail::number_column(rows)}, {"Precision", detail::number_column(precision)},
                {"Recall", detail::number_column(recall)}, {"F1", detail::number_column(f1)}, {"ROC AUC", detail::number_column(auc)}});
}

// The ROC curve of a yes-or-no model, one row for each distinct probability, from the strictest threshold down.
inline Frame roc(const Scored& scored) {
  if (scored.multiclass) throw pluss::Error("The ROC curve is drawn for a yes-or-no column; for several classes read ROC AUC in By class");
  return Frame({{"Threshold", detail::number_column(detail::to_vector(scored.score.roc_thresholds))},
                {"False positive rate", detail::number_column(detail::to_vector(scored.score.roc_fpr))},
                {"True positive rate", detail::number_column(detail::to_vector(scored.score.roc_tpr))}});
}

}  // namespace pluss::bi::editor::models

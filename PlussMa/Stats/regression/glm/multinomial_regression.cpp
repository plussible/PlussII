#include "pluss/subsp/stats/classification.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"
#include "pluss/subsp/stats/tails.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace pluss::subsp::stats::classification {
namespace {

using pluss::ScalarType;
using pluss::Series;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// A pivot smaller than this fraction of the largest entry of the information matrix means the predictors are collinear.
constexpr double kPivotTolerance = 1e-12;
// The step is halved at most this many times when it does not raise the likelihood.
constexpr int kMaxHalvings = 40;
Series matrix_series_(const std::vector<double>& values, std::int64_t rows, std::int64_t cols) {
  const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  return pluss::make_series(values, {rows, cols}, cfg);
}

// y as host values and x as a row-major [n, p] host matrix.
void host_inputs_(const Series& y, const Series& x, const char* op, std::vector<double>& yv, std::vector<double>& xv, std::int64_t& rows,
                  std::int64_t& cols) {
  PLUSS_CHECK(y.dim() == 1, std::string(op) + ": y must be a rank-one Series");
  yv = y.to(pluss::pCPU, ScalarType::Float64).host<double>();
  PLUSS_CHECK(x.dim() == 1 || x.dim() == 2, std::string(op) + ": x must be [n] or [n, p]");
  rows = x.size(0);
  cols = x.dim() == 1 ? 1 : x.size(1);
  if (rows * cols > 0) xv = x.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
}

// Solves A d = b for symmetric positive definite A (n x n, row major) by Gaussian elimination with partial pivoting; false when singular.
bool solve_(std::vector<double> A, std::vector<double> b, std::size_t n, std::vector<double>& d, double scale) {
  for (std::size_t c = 0; c < n; ++c) {
    std::size_t pivot = c;
    for (std::size_t r = c + 1; r < n; ++r)
      if (std::abs(A[r * n + c]) > std::abs(A[pivot * n + c])) pivot = r;
    if (std::abs(A[pivot * n + c]) <= kPivotTolerance * scale) return false;
    if (pivot != c) {
      for (std::size_t j = 0; j < n; ++j) std::swap(A[c * n + j], A[pivot * n + j]);
      std::swap(b[c], b[pivot]);
    }
    for (std::size_t r = c + 1; r < n; ++r) {
      const double f = A[r * n + c] / A[c * n + c];
      if (f == 0.0) continue;
      for (std::size_t j = c; j < n; ++j) A[r * n + j] -= f * A[c * n + j];
      b[r] -= f * b[c];
    }
  }
  d.assign(n, 0.0);
  for (std::size_t i = n; i-- > 0;) {
    double s = b[i];
    for (std::size_t j = i + 1; j < n; ++j) s -= A[i * n + j] * d[j];
    d[i] = s / A[i * n + i];
  }
  return true;
}

// The probabilities of the K classes of one row from its linear predictors for classes 1..K-1 (class 0 has predictor 0).
void softmax_(const double* eta, std::size_t classes, double* out) {
  double top = 0.0;
  for (std::size_t k = 1; k < classes; ++k) top = std::max(top, eta[k - 1]);
  double sum = std::exp(-top);
  out[0] = sum;
  for (std::size_t k = 1; k < classes; ++k) sum += (out[k] = std::exp(eta[k - 1] - top));
  for (std::size_t k = 0; k < classes; ++k) out[k] /= sum;
}

struct Design {
  std::size_t n = 0, terms = 0, classes = 0;
  std::vector<double> x;   // [n, terms]
  std::vector<std::size_t> label;
};

// The log-likelihood at the coefficients b ([K-1, terms] row major), and the probabilities of every row when `probs` is given.
double log_likelihood_(const Design& d, const std::vector<double>& b, std::vector<double>* probs) {
  std::vector<double> eta(d.classes - 1), p(d.classes);
  if (probs) probs->assign(d.n * d.classes, 0.0);
  double ll = 0.0;
  for (std::size_t i = 0; i < d.n; ++i) {
    for (std::size_t k = 0; k + 1 < d.classes; ++k) {
      double s = 0.0;
      for (std::size_t j = 0; j < d.terms; ++j) s += b[k * d.terms + j] * d.x[i * d.terms + j];
      eta[k] = s;
    }
    softmax_(eta.data(), d.classes, p.data());
    ll += std::log(std::max(p[d.label[i]], std::numeric_limits<double>::min()));
    if (probs) std::copy(p.begin(), p.end(), probs->begin() + static_cast<std::ptrdiff_t>(i * d.classes));
  }
  return ll;
}

}  // namespace

MultinomialFitResult multinomial_fit(const Series& y, const Series& x, const MultinomialOptions& options) {
  const char* op = "subsp::stats::classification::multinomial_fit";
  PLUSS_CHECK(options.alpha > 0.0 && options.alpha < 1.0, std::string(op) + ": alpha must be between 0 and 1");
  PLUSS_CHECK(options.max_iter >= 1, std::string(op) + ": max_iter must be at least 1");
  std::vector<double> yv, xv;
  std::int64_t rows = 0, cols = 0;
  host_inputs_(y, x, op, yv, xv, rows, cols);
  PLUSS_CHECK(static_cast<std::int64_t>(yv.size()) == rows, std::string(op) + ": row mismatch between y and X");

  MultinomialFitResult out;
  const std::size_t terms = static_cast<std::size_t>(cols) + (options.add_intercept ? 1 : 0);
  Design d;
  d.terms = terms;
  double top_class = -1.0;
  for (std::int64_t i = 0; i < rows; ++i) {
    bool missing = std::isnan(yv[static_cast<std::size_t>(i)]);
    for (std::int64_t j = 0; j < cols; ++j) missing = missing || !std::isfinite(xv[static_cast<std::size_t>(i * cols + j)]);
    if (missing) {
      PLUSS_CHECK(options.drop_missing, std::string(op) + ": row " + std::to_string(i) + " has a missing value");
      ++out.dropped_observations;
      continue;
    }
    const double label = yv[static_cast<std::size_t>(i)];
    PLUSS_CHECK(label >= 0.0 && label == std::floor(label), std::string(op) + ": y must hold class numbers 0, 1, 2, ...");
    top_class = std::max(top_class, label);
    d.label.push_back(static_cast<std::size_t>(label));
    if (options.add_intercept) d.x.push_back(1.0);
    for (std::int64_t j = 0; j < cols; ++j) d.x.push_back(xv[static_cast<std::size_t>(i * cols + j)]);
  }
  d.n = d.label.size();
  d.classes = static_cast<std::size_t>(top_class + 1.0);
  PLUSS_CHECK(d.n > 0, std::string(op) + ": no complete rows to fit");
  PLUSS_CHECK(d.classes >= 2, std::string(op) + ": y needs at least two classes");
  std::vector<double> counts(d.classes, 0.0);
  for (const auto l : d.label) counts[l] += 1.0;
  for (std::size_t k = 0; k < d.classes; ++k)
    PLUSS_CHECK(counts[k] > 0.0, std::string(op) + ": class " + std::to_string(k) + " has no rows");
  const std::size_t unknowns = (d.classes - 1) * terms;
  PLUSS_CHECK(d.n > unknowns, std::string(op) + ": too few rows for " + std::to_string(unknowns) + " coefficients");

  // Newton's method on the log-likelihood: the gradient and the information matrix are sums over rows of the residual and the
  // covariance of the class indicator, times the outer product of the row of x. Each step is halved until the likelihood rises.
  std::vector<double> beta(unknowns, 0.0), probs, step;
  double ll = log_likelihood_(d, beta, &probs);
  std::vector<double> info(unknowns * unknowns), grad(unknowns);
  const auto accumulate = [&] {
    std::fill(info.begin(), info.end(), 0.0);
    std::fill(grad.begin(), grad.end(), 0.0);
    for (std::size_t i = 0; i < d.n; ++i) {
      const double* p = probs.data() + i * d.classes;
      const double* xi = d.x.data() + i * terms;
      for (std::size_t k = 1; k < d.classes; ++k) {
        const double resid = (d.label[i] == k ? 1.0 : 0.0) - p[k];
        for (std::size_t j = 0; j < terms; ++j) grad[(k - 1) * terms + j] += resid * xi[j];
        for (std::size_t l = 1; l < d.classes; ++l) {
          const double w = p[k] * ((k == l ? 1.0 : 0.0) - p[l]);
          for (std::size_t j = 0; j < terms; ++j)
            for (std::size_t m = 0; m < terms; ++m) info[((k - 1) * terms + j) * unknowns + (l - 1) * terms + m] += w * xi[j] * xi[m];
        }
      }
    }
  };
  double scale = 0.0;
  for (; out.iterations < options.max_iter;) {
    accumulate();
    scale = 0.0;
    for (std::size_t i = 0; i < unknowns; ++i) scale = std::max(scale, std::abs(info[i * unknowns + i]));
    PLUSS_CHECK(solve_(info, grad, unknowns, step, scale), std::string(op) + ": the predictors are collinear, or they separate the classes perfectly");
    ++out.iterations;
    double factor = 1.0, next_ll = ll;
    std::vector<double> trial(unknowns), trial_probs;
    for (int half = 0; half <= kMaxHalvings; ++half, factor *= 0.5) {
      for (std::size_t i = 0; i < unknowns; ++i) trial[i] = beta[i] + factor * step[i];
      next_ll = log_likelihood_(d, trial, &trial_probs);
      if (next_ll >= ll - 1e-12 * std::abs(ll)) break;
    }
    double largest = 0.0;
    for (std::size_t i = 0; i < unknowns; ++i) largest = std::max(largest, std::abs(trial[i] - beta[i]));
    beta = trial;
    probs = trial_probs;
    ll = next_ll;
    if (largest < options.tol) {
      out.converged = true;
      break;
    }
  }

  // Standard errors from the inverse of the information matrix at the solution.
  accumulate();
  scale = 0.0;
  for (std::size_t i = 0; i < unknowns; ++i) scale = std::max(scale, std::abs(info[i * unknowns + i]));
  std::vector<double> variance(unknowns, 0.0), unit(unknowns, 0.0), column;
  for (std::size_t c = 0; c < unknowns; ++c) {
    std::fill(unit.begin(), unit.end(), 0.0);
    unit[c] = 1.0;
    PLUSS_CHECK(solve_(info, unit, unknowns, column, scale), std::string(op) + ": the predictors are collinear, or they separate the classes perfectly");
    variance[c] = column[c];
  }
  const double z_crit = pluss::subsp::stats::tails::normal_isf(0.5 * options.alpha);
  std::vector<double> se(unknowns), z(unknowns), pv(unknowns), lo(unknowns), hi(unknowns);
  for (std::size_t i = 0; i < unknowns; ++i) {
    se[i] = std::sqrt(std::max(variance[i], 0.0));
    z[i] = beta[i] / se[i];
    pv[i] = 2.0 * pluss::subsp::stats::tails::normal_sf(std::abs(z[i]));
    lo[i] = beta[i] - z_crit * se[i];
    hi[i] = beta[i] + z_crit * se[i];
  }

  // The null model has only the class shares; its likelihood is the sum over rows of the log share of the row's class.
  double null_ll = 0.0;
  for (std::size_t k = 0; k < d.classes; ++k) null_ll += counts[k] * std::log(counts[k] / static_cast<double>(d.n));

  out.nobs = static_cast<std::int64_t>(d.n);
  out.classes = static_cast<std::int64_t>(d.classes);
  for (std::size_t j = 0; j < terms; ++j) {
    const std::size_t shift = options.add_intercept ? 1 : 0;
    if (options.add_intercept && j == 0) out.coefficient_names.push_back("const");
    else if (j - shift < options.predictor_names.size()) out.coefficient_names.push_back(options.predictor_names[j - shift]);
    else out.coefficient_names.push_back("x" + std::to_string(j - shift + 1));
  }
  const auto rowsK = static_cast<std::int64_t>(d.classes) - 1, cols_t = static_cast<std::int64_t>(terms);
  out.coefficients = matrix_series_(beta, rowsK, cols_t);
  out.std_errors = matrix_series_(se, rowsK, cols_t);
  out.z_values = matrix_series_(z, rowsK, cols_t);
  out.p_values = matrix_series_(pv, rowsK, cols_t);
  out.conf_lower = matrix_series_(lo, rowsK, cols_t);
  out.conf_upper = matrix_series_(hi, rowsK, cols_t);
  out.fitted_probabilities = matrix_series_(probs, static_cast<std::int64_t>(d.n), static_cast<std::int64_t>(d.classes));
  out.log_likelihood = ll;
  out.null_log_likelihood = null_ll;
  out.pseudo_rsquared = null_ll != 0.0 ? 1.0 - ll / null_ll : kNaN;
  out.lr_statistic = std::max(0.0, 2.0 * (ll - null_ll));
  out.lr_df = static_cast<double>((d.classes - 1) * (terms - (options.add_intercept ? 1 : 0)));
  out.lr_p_value = out.lr_df > 0.0 ? pluss::subsp::stats::tails::chi2_sf(out.lr_statistic, out.lr_df) : kNaN;
  out.aic = -2.0 * ll + 2.0 * static_cast<double>(unknowns);
  out.bic = -2.0 * ll + std::log(static_cast<double>(d.n)) * static_cast<double>(unknowns);
  return out;
}

Series multinomial_predict(const MultinomialFitResult& fit, const Series& x) {
  const char* op = "subsp::stats::classification::multinomial_predict";
  PLUSS_CHECK(fit.coefficients.defined(), std::string(op) + ": the fit is empty");
  PLUSS_CHECK(x.dim() == 1 || x.dim() == 2, std::string(op) + ": x must be [n] or [n, p]");
  const std::int64_t rows = x.size(0), cols = x.dim() == 1 ? 1 : x.size(1);
  const auto beta = fit.coefficients.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  const std::size_t terms = fit.coefficient_names.size(), classes = static_cast<std::size_t>(fit.classes);
  const bool intercept = !fit.coefficient_names.empty() && fit.coefficient_names.front() == "const";
  PLUSS_CHECK(static_cast<std::size_t>(cols) + (intercept ? 1 : 0) == terms, std::string(op) + ": x has a different number of predictors than the fit");
  std::vector<double> xv;
  if (rows * cols > 0) xv = x.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  std::vector<double> out(static_cast<std::size_t>(rows) * classes), eta(classes - 1), p(classes);
  for (std::int64_t i = 0; i < rows; ++i) {
    for (std::size_t k = 0; k + 1 < classes; ++k) {
      double s = intercept ? beta[k * terms] : 0.0;
      for (std::int64_t j = 0; j < cols; ++j) s += beta[k * terms + (intercept ? 1 : 0) + static_cast<std::size_t>(j)] * xv[static_cast<std::size_t>(i * cols + j)];
      eta[k] = s;
    }
    softmax_(eta.data(), classes, p.data());
    std::copy(p.begin(), p.end(), out.begin() + static_cast<std::ptrdiff_t>(static_cast<std::size_t>(i) * classes));
  }
  return matrix_series_(out, rows, static_cast<std::int64_t>(classes));
}

namespace {

std::string fixed_(double x, int digits = 4) {
  if (std::isnan(x)) return "nan";
  if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
  std::ostringstream o;
  o << std::fixed << std::setprecision(digits) << x;
  return o.str();
}

}  // namespace

static std::ostream& print_(std::ostream& os, const MultinomialFitResult& fit) {
  PLUSS_CHECK(fit.coefficients.defined(), "subsp::stats::classification::summary: the fit is empty");
  constexpr int kWidth = 78;
  const std::string heavy(kWidth, '='), light(kWidth, '-');
  const auto row = [&](const std::string& l1, const std::string& v1, const std::string& l2, const std::string& v2) {
    os << std::left << std::setw(22) << l1 << std::right << std::setw(16) << v1 << "   " << std::left << std::setw(22) << l2 << std::right << std::setw(15) << v2 << '\n';
  };
  const std::size_t terms = fit.coefficient_names.size(), classes = static_cast<std::size_t>(fit.classes);
  os << "                   Multinomial Logistic Regression Results                    \n" << heavy << '\n';
  row("Classes:", std::to_string(fit.classes), "Log-Likelihood:", fixed_(fit.log_likelihood));
  row("No. Observations:", std::to_string(fit.nobs), "Null Log-Likelihood:", fixed_(fit.null_log_likelihood));
  row("Rows left out:", std::to_string(fit.dropped_observations), "Pseudo R-squared:", fixed_(fit.pseudo_rsquared));
  row("Reference class:", "0", "LR statistic:", fixed_(fit.lr_statistic));
  row("Newton steps:", std::to_string(fit.iterations), "LR df:", fixed_(fit.lr_df, 0));
  row("Converged:", fit.converged ? "yes" : "no", "Prob (LR statistic):", fixed_(fit.lr_p_value));
  row("AIC:", fixed_(fit.aic), "BIC:", fixed_(fit.bic));
  os << heavy << '\n';
  const auto b = fit.coefficients.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  const auto se = fit.std_errors.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  const auto zv = fit.z_values.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  const auto pv = fit.p_values.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  const auto lo = fit.conf_lower.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  const auto hi = fit.conf_upper.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({-1}).host<double>();
  for (std::size_t k = 1; k < classes; ++k) {
    os << "Class " << k << " against class 0\n";
    os << std::left << std::setw(16) << "" << std::right << std::setw(12) << "coef" << std::setw(12) << "std err" << std::setw(12) << "z" << std::setw(12) << "P>|z|" << std::setw(12) << "[lower" << std::setw(12) << "upper]" << '\n' << light << '\n';
    for (std::size_t j = 0; j < terms; ++j) {
      const std::size_t at = (k - 1) * terms + j;
      os << std::left << std::setw(16) << fit.coefficient_names[j] << std::right << std::setw(12) << fixed_(b[at]) << std::setw(12) << fixed_(se[at]) << std::setw(12) << fixed_(zv[at])
         << std::setw(12) << fixed_(pv[at]) << std::setw(12) << fixed_(lo[at]) << std::setw(12) << fixed_(hi[at]) << '\n';
    }
    os << '\n';
  }
  return os;
}

std::string summary(const MultinomialFitResult& fit) {
  std::ostringstream oss;
  print_(oss, fit);
  return oss.str();
}

}  // namespace pluss::subsp::stats::classification

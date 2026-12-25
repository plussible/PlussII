#include "pluss/subsp/stats/diagnostics.h"

#include "../design_rank.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"
#include "pluss/subsp/math/linalg.h"
#include "pluss/subsp/stats/tails.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace pluss::subsp::stats::diagnostics {
namespace {

using pluss::Config;
using pluss::ScalarType;
using pluss::Series;
namespace linalg = pluss::subsp::math::linalg;
using pluss::subsp::stats::regression::detail::design_rank;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

double scalar_(const Series& x) { return x.to(ScalarType::Float64).reshape({1}).host<double>().front(); }

Config f64_like_(const Series& like) { return Config{}.with_dtype(ScalarType::Float64).with_platform(like.platform()); }

Series as_matrix_(const Series& x, const char* op) {
  PLUSS_CHECK(x.defined(), std::string(op) + ": the design matrix is undefined");
  const auto s = x.sizes();
  PLUSS_CHECK(s.size() == 2 && s[0] > 0 && s[1] > 0, std::string(op) + ": the design must be a matrix with rows and columns");
  return x.to(x.platform(), ScalarType::Float64).contiguous();
}

Series as_vector_(const Series& v, std::int64_t n, const char* op, const char* what) {
  PLUSS_CHECK(v.defined(), std::string(op) + ": " + what + " is undefined");
  PLUSS_CHECK(v.numel() == n, std::string(op) + ": " + what + " must have one value per row of the design");
  return v.to(v.platform(), ScalarType::Float64).reshape({n}).contiguous();
}

// A column is a constant when every row holds the same non-zero value.
std::vector<bool> constant_columns_(const Series& x) {
  const Series spread = x.sub(x.slice(0, 0, 1)).abs().sum(0, false).to(pluss::pCPU, ScalarType::Float64);
  const Series first = x.select(0, 0).to(pluss::pCPU, ScalarType::Float64);
  const auto s = spread.items<double>();
  const auto f = first.items<double>();
  std::vector<bool> out(s.size());
  for (std::size_t j = 0; j < s.size(); ++j) out[j] = s[j] == 0.0 && f[j] != 0.0;
  return out;
}

bool any_(const std::vector<bool>& v) { return std::find(v.begin(), v.end(), true) != v.end(); }

struct Lsq {
  Series resid = pluss::series::undefined();
  Series fitted = pluss::series::undefined();
  double rss = 0.0;
  double tss = 0.0;
  std::int64_t rank = 0;
  std::int64_t n = 0;
  bool constant = false;
  double rsquared() const { return tss > 0.0 ? 1.0 - rss / tss : 0.0; }
  // Degrees of freedom of the model: the rank less one when the design holds a constant.
  std::int64_t df_model() const { return constant ? rank - 1 : rank; }
};

Lsq lsq_(const Series& y, const Series& x, double rcond) {
  Lsq out;
  out.n = x.sizes()[0];
  const auto rank = design_rank(x, rcond);
  out.rank = rank.rank;
  const Series beta = linalg::pinverse(x, rank.pinv_rcond).matmul(y.reshape({out.n, 1}));
  out.fitted = x.matmul(beta).reshape({out.n});
  out.resid = y.sub(out.fitted);
  out.rss = scalar_(out.resid.pow(2.0).sum());
  out.constant = any_(constant_columns_(x));
  out.tss = out.constant ? scalar_(y.sub(y.mean()).pow(2.0).sum()) : scalar_(y.pow(2.0).sum());
  return out;
}

// The chi-square and F forms of "all slopes of this regression are zero", from its R-squared.
TestResult slopes_test_(const Lsq& fit, double lm) {
  TestResult t;
  const double dfm = static_cast<double>(fit.df_model());
  const double dfr = static_cast<double>(fit.n - fit.rank);
  const double r2 = fit.rsquared();
  t.statistic = lm;
  t.df = dfm;
  t.p_value = dfm > 0.0 ? tails::chi2_sf(lm, dfm) : kNaN;
  t.f_df_num = dfm;
  t.f_df_den = dfr;
  t.f_statistic = (dfm > 0.0 && dfr > 0.0 && r2 < 1.0) ? (r2 / dfm) / ((1.0 - r2) / dfr) : kNaN;
  t.f_p_value = std::isnan(t.f_statistic) ? kNaN : tails::f_sf(t.f_statistic, dfm, dfr);
  return t;
}

}  // namespace

double durbin_watson(const Series& residuals, Config) {
  const char* op = "subsp::stats::diagnostics::durbin_watson";
  PLUSS_CHECK(residuals.defined(), std::string(op) + ": residuals are undefined");
  const Series e = residuals.to(residuals.platform(), ScalarType::Float64).reshape({residuals.numel()}).contiguous();
  const std::int64_t n = e.numel();
  const double sse = n > 0 ? scalar_(e.pow(2.0).sum()) : 0.0;
  if (n < 2 || !(sse > 0.0)) return kNaN;
  const Series d = e.slice(0, 1, n).sub(e.slice(0, 0, n - 1));
  return scalar_(d.pow(2.0).sum()) / sse;
}

Series hat_values(const Series& design, const InfluenceOptions& options, Config) {
  const char* op = "subsp::stats::diagnostics::hat_values";
  const Series x = as_matrix_(design, op);
  const std::int64_t n = x.sizes()[0];
  Series xs = x;
  if (options.weights.defined()) {
    const Series w = as_vector_(options.weights, n, op, "weights");
    PLUSS_CHECK(scalar_(w.ge(0.0).all()) > 0.5, std::string(op) + ": weights must be non-negative");
    xs = x.mul(w.sqrt().reshape({n, 1}));
  }
  const auto rank = design_rank(xs, options.rcond);
  const Series pinv = linalg::pinverse(xs, rank.pinv_rcond);
  return xs.mul(pinv.transpose(0, 1)).sum(1, false);
}

Influence influence(const Series& design, const Series& residuals, const InfluenceOptions& options, Config cfg) {
  const char* op = "subsp::stats::diagnostics::influence";
  const Series x = as_matrix_(design, op);
  const std::int64_t n = x.sizes()[0];
  const Series e = as_vector_(residuals, n, op, "residuals");
  PLUSS_CHECK(std::isnan(options.scale) || (std::isfinite(options.scale) && options.scale > 0.0), std::string(op) + ": scale must be positive");

  Series xs = x;
  if (options.weights.defined()) {
    const Series w = as_vector_(options.weights, n, op, "weights");
    PLUSS_CHECK(scalar_(w.ge(0.0).all()) > 0.5, std::string(op) + ": weights must be non-negative");
    xs = x.mul(w.sqrt().reshape({n, 1}));
  }
  const auto drank = design_rank(xs, options.rcond);
  const std::int64_t rank = options.rank > 0 ? options.rank : drank.rank;
  PLUSS_CHECK(rank < n, std::string(op) + ": the design needs more rows than its rank");
  const Series h = xs.mul(linalg::pinverse(xs, drank.pinv_rcond).transpose(0, 1)).sum(1, false);

  const Series e2 = e.pow(2.0);
  const double sse = scalar_(e2.sum());
  const double scale = std::isnan(options.scale) ? sse / static_cast<double>(n - rank) : options.scale;
  const Series room = h.mul(-1.0).add(1.0);  // 1 - leverage

  Influence out;
  out.leverage = h;
  out.scale = scale;
  out.rank = rank;
  out.standardized = e.div(room.mul(scale).sqrt());
  if (n - rank > 1) {
    const Series s2 = e2.div(room).mul(-1.0).add(sse).div(static_cast<double>(n - rank - 1));  // scale with the row left out
    out.studentized = e.div(s2.mul(room).sqrt());
  } else {
    out.studentized = pluss::series::full({n}, kNaN, f64_like_(x));
  }
  out.cooks_distance = e2.mul(h).div(room.pow(2.0).mul(scale * static_cast<double>(rank)));
  out.dffits = out.studentized.mul(h.div(room).sqrt());
  (void)cfg;
  return out;
}

Series variance_inflation(const Series& design, double rcond, Config) {
  const char* op = "subsp::stats::diagnostics::variance_inflation";
  const Series x = as_matrix_(design, op);
  const std::int64_t k = x.sizes()[1];
  const auto constants = constant_columns_(x);
  const auto rank = design_rank(x, rcond);
  const Series pinv = linalg::pinverse(x, rank.pinv_rcond);
  const auto inverse = pinv.matmul(pinv.transpose(0, 1)).diagonal().reshape({k}).to(pluss::pCPU, ScalarType::Float64).items<double>();
  const auto uncentered = x.pow(2.0).sum(0, false).to(pluss::pCPU, ScalarType::Float64).items<double>();
  const auto centered = x.sub(x.mean(0, true)).pow(2.0).sum(0, false).to(pluss::pCPU, ScalarType::Float64).items<double>();
  const std::int64_t held = static_cast<std::int64_t>(std::count(constants.begin(), constants.end(), true));
  std::vector<double> out(static_cast<std::size_t>(k));
  for (std::int64_t j = 0; j < k; ++j) {
    const std::size_t c = static_cast<std::size_t>(j);
    // The others hold a constant when the design has one that is not this column.
    const bool others_constant = held - (constants[c] ? 1 : 0) > 0;
    out[c] = inverse[c] * (others_constant ? centered[c] : uncentered[c]);
  }
  return pluss::make_series(out, {k}, f64_like_(x));
}

TestResult breusch_pagan(const Series& residuals, const Series& design, bool studentize, double rcond, Config) {
  const char* op = "subsp::stats::diagnostics::breusch_pagan";
  const Series x = as_matrix_(design, op);
  const std::int64_t n = x.sizes()[0];
  const Series e = as_vector_(residuals, n, op, "residuals");
  Series target = e.pow(2.0);
  if (!studentize) target = target.div(scalar_(target.mean()));
  const Lsq fit = lsq_(target, x, rcond);
  PLUSS_CHECK(fit.df_model() > 0, std::string(op) + ": the design needs a column besides the constant");
  PLUSS_CHECK(fit.tss > 0.0, std::string(op) + ": the squared residuals do not vary");
  const double lm = studentize ? static_cast<double>(n) * fit.rsquared() : 0.5 * (fit.tss - fit.rss);
  return slopes_test_(fit, lm);
}

TestResult white_test(const Series& residuals, const Series& design, double rcond, Config) {
  const char* op = "subsp::stats::diagnostics::white_test";
  const Series x = as_matrix_(design, op);
  const std::int64_t n = x.sizes()[0];
  const std::int64_t k = x.sizes()[1];
  const Series e = as_vector_(residuals, n, op, "residuals");
  Series aux = x;
  for (std::int64_t i = 0; i < k; ++i)
    for (std::int64_t j = i; j < k; ++j) aux = aux.unite({x.select(1, i).mul(x.select(1, j)).reshape({n, 1})}, 1);
  const Lsq fit = lsq_(e.pow(2.0), aux, rcond);
  PLUSS_CHECK(fit.df_model() > 0, std::string(op) + ": the design needs a column besides the constant");
  PLUSS_CHECK(fit.tss > 0.0, std::string(op) + ": the squared residuals do not vary");
  return slopes_test_(fit, static_cast<double>(n) * fit.rsquared());
}

TestResult reset_test(const Series& y, const Series& design, std::int64_t power, double rcond, Config) {
  const char* op = "subsp::stats::diagnostics::reset_test";
  PLUSS_CHECK(power >= 2, std::string(op) + ": power must be at least 2");
  const Series x = as_matrix_(design, op);
  const std::int64_t n = x.sizes()[0];
  const Series yv = as_vector_(y, n, op, "y");
  const Lsq base = lsq_(yv, x, rcond);
  Series aug = x;
  for (std::int64_t p = 2; p <= power; ++p) aug = aug.unite({base.fitted.pow(static_cast<double>(p)).reshape({n, 1})}, 1);
  const Lsq full = lsq_(yv, aug, rcond);
  const double dfn = static_cast<double>(full.rank - base.rank);
  const double dfd = static_cast<double>(n - full.rank);
  PLUSS_CHECK(dfn > 0.0 && dfd > 0.0, std::string(op) + ": the powers of the fitted values add no column, or no rows are left");
  TestResult t;
  t.f_df_num = dfn;
  t.f_df_den = dfd;
  t.f_statistic = ((base.rss - full.rss) / dfn) / (full.rss / dfd);
  t.f_p_value = tails::f_sf(t.f_statistic, dfn, dfd);
  t.statistic = t.f_statistic * dfn;
  t.df = dfn;
  t.p_value = tails::chi2_sf(t.statistic, dfn);
  return t;
}

TestResult breusch_godfrey(const Series& residuals, const Series& design, std::int64_t lags, double rcond, Config) {
  const char* op = "subsp::stats::diagnostics::breusch_godfrey";
  const Series x = as_matrix_(design, op);
  const std::int64_t n = x.sizes()[0];
  PLUSS_CHECK(lags >= 1 && lags < n, std::string(op) + ": lags must be at least 1 and less than the number of rows");
  const Series e = as_vector_(residuals, n, op, "residuals");
  Series aug = x;
  for (std::int64_t l = 1; l <= lags; ++l) {
    const Series shifted = pluss::series::zeros({l}, f64_like_(x)).unite({e.slice(0, 0, n - l)}, 0);
    aug = aug.unite({shifted.reshape({n, 1})}, 1);
  }
  const Lsq without = lsq_(e, x, rcond);
  const Lsq with = lsq_(e, aug, rcond);
  const double dfn = static_cast<double>(with.rank - without.rank);
  const double dfd = static_cast<double>(n - with.rank);
  PLUSS_CHECK(dfn > 0.0 && dfd > 0.0, std::string(op) + ": the lagged residuals add no column, or no rows are left");
  TestResult t;
  t.statistic = static_cast<double>(n) * with.rsquared();
  t.df = static_cast<double>(lags);
  t.p_value = tails::chi2_sf(t.statistic, t.df);
  t.f_df_num = dfn;
  t.f_df_den = dfd;
  t.f_statistic = ((without.rss - with.rss) / dfn) / (with.rss / dfd);
  t.f_p_value = tails::f_sf(t.f_statistic, dfn, dfd);
  return t;
}

}  // namespace pluss::subsp::stats::diagnostics

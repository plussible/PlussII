#include "pluss/subsp/stats/regression.h"

#include "../clean_rows.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"
#include "pluss/subsp/stats/tails.h"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace pluss::subsp::stats::regression {
namespace dg = pluss::subsp::stats::diagnostics;

namespace {
using pluss::Series;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// The same floor as the fit: a mean closer than this to the edge of its range is held there.
constexpr double kMinMu = 1e-10;

double scalar_(const Series& x) { return x.to(pluss::ScalarType::Float64).reshape({1}).host<double>().front(); }

Series variance_(const Series& mu, GLMFamily family) {
  switch (family) {
    case GLMFamily::Normal: return pluss::series::ones_like(mu);
    case GLMFamily::Binomial: return mu.mul(mu.mul(-1.0).add(1.0)).maximum(kMinMu);
    case GLMFamily::Poisson: return mu.maximum(kMinMu);
  }
  return mu;
}

// Square of the derivative of the link at the mean.
Series link_slope_squared_(const Series& mu, GLMLink link) {
  switch (link) {
    case GLMLink::Log: return mu.maximum(kMinMu).pow(-2.0);
    case GLMLink::Logit: return mu.mul(mu.mul(-1.0).add(1.0)).maximum(kMinMu).pow(-2.0);
    default: return pluss::series::ones_like(mu);
  }
}

// Half the unit deviance of each row, weights not applied.
Series unit_deviance_(const Series& y, const Series& mu, GLMFamily family) {
  const auto xlogy = [](const Series& a, const Series& b) { return a.mul(a.maximum(kMinMu).div(b).log()).where(a.gt(0.0), pluss::series::zeros_like(a)); };
  switch (family) {
    case GLMFamily::Normal: return y.sub(mu).pow(2.0);
    case GLMFamily::Poisson: return xlogy(y, mu).sub(y.sub(mu)).mul(2.0);
    case GLMFamily::Binomial: {
      const Series one_y = y.mul(-1.0).add(1.0);
      const Series one_mu = mu.mul(-1.0).add(1.0).maximum(kMinMu);
      return xlogy(y, mu).add(xlogy(one_y, one_mu)).mul(2.0);
    }
  }
  return y;
}
}  // namespace

GLMReport glm_report(const GLMFitResult& fit, const Series& y, const Series& x, const GLMOptions& options, pluss::Config cfg) {
  const char* op = "subsp::stats::regression::glm_report";
  PLUSS_CHECK(fit.coefficients.defined() && fit.fitted_values.defined(), std::string(op) + ": the fit is empty");
  const auto rows = detail::used_rows(y, x, options.weights, options.offset, op);
  PLUSS_CHECK(rows.n == fit.nobs, std::string(op) + ": y, x and options do not give the rows of the fit");
  PLUSS_CHECK(options.family == fit.family, std::string(op) + ": the family differs from the fit");
  const std::int64_t n = rows.n;
  const auto f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(rows.x.platform());
  const Series design = fit.has_intercept ? pluss::series::ones({n, 1}, f64).unite({rows.x}, 1) : rows.x;
  const std::int64_t k = design.sizes()[1];
  PLUSS_CHECK(k == fit.k_params, std::string(op) + ": x does not have the columns of the fit");

  const Series mu = fit.fitted_values.to(f64.platform, f64.dtype).reshape({n});
  const Series sqrt_w = rows.weight.sqrt();
  const Series variance = variance_(mu, fit.family);

  GLMReport out;
  out.nobs = n;
  out.coefficient_names = fit.coefficient_names;
  out.pearson_residuals = rows.y.sub(mu).mul(sqrt_w).div(variance.sqrt());
  const Series unit = unit_deviance_(rows.y, mu, fit.family).mul(rows.weight);
  const Series sign = rows.y.sub(mu).sign();
  out.deviance_residuals = unit.maximum(0.0).sqrt().mul(sign);

  // Leverage and Cook's distance come from the design weighted as the last step of the fit weighted it.
  const Series working = rows.weight.div(variance.mul(link_slope_squared_(mu, fit.link)));
  dg::InfluenceOptions io;
  io.weights = working;
  io.scale = fit.dispersion;
  io.rank = fit.rank;
  io.rcond = 1e-12;
  const auto inf = dg::influence(design, out.pearson_residuals, io, cfg);
  out.leverage = inf.leverage;
  out.standardized_residuals = inf.standardized;
  out.cooks_distance = inf.cooks_distance;
  out.max_cooks_distance = scalar_(inf.cooks_distance.max());

  out.pearson_chi2 = scalar_(out.pearson_residuals.pow(2.0).sum());
  const double dfr = static_cast<double>(fit.df_resid);
  out.dispersion_ratio = dfr > 0.0 ? out.pearson_chi2 / dfr : kNaN;
  const double nan = kNaN;
  const auto chi_fit = [&](double statistic) {
    dg::TestResult t{statistic, dfr, dfr > 0.0 ? tails::chi2_sf(statistic, dfr) : nan, nan, nan, nan, nan};
    return t;
  };
  out.pearson_fit = chi_fit(out.pearson_chi2);
  out.deviance_fit = chi_fit(fit.deviance);

  const double dfm = static_cast<double>(fit.df_model);
  const double lr = (fit.null_deviance - fit.deviance) / fit.dispersion;
  out.likelihood_ratio = dg::TestResult{lr, dfm, dfm > 0.0 ? tails::chi2_sf(lr, dfm) : nan, nan, nan, nan, nan};

  const Series z = fit.z_values.to(f64.platform, f64.dtype).reshape({k});
  out.wald_chi2 = z.pow(2.0);
  const auto wald = out.wald_chi2.to(pluss::pCPU, pluss::ScalarType::Float64).items<double>();
  std::vector<double> wp(wald.size());
  for (std::size_t i = 0; i < wald.size(); ++i) wp[i] = tails::chi2_sf(wald[i], 1.0);
  out.wald_p_values = pluss::make_series(wp, {k}, f64);

  out.vif = dg::variance_inflation(design, io.rcond, cfg);

  out.overdispersion = dg::TestResult{nan, nan, nan, nan, nan, nan, nan};
  if (fit.family == GLMFamily::Poisson) {
    // Cameron and Trivedi: regress ((y - mu)^2 - y) / mu on mu, without a constant; a positive slope says the variance outgrows the mean.
    const Series target = rows.y.sub(mu).pow(2.0).sub(rows.y).div(mu.maximum(kMinMu));
    const double sxx = scalar_(rows.weight.mul(mu).mul(mu).sum());
    const double slope = scalar_(rows.weight.mul(mu).mul(target).sum()) / sxx;
    const double rss = scalar_(rows.weight.mul(target.sub(mu.mul(slope)).pow(2.0)).sum());
    const double t = slope / std::sqrt(rss / (static_cast<double>(n) - 1.0) / sxx);
    out.overdispersion.statistic = t;
    out.overdispersion.df = static_cast<double>(n) - 1.0;
    out.overdispersion.p_value = 0.5 * tails::student_t_two_sided(std::abs(t), out.overdispersion.df);
    if (t < 0.0) out.overdispersion.p_value = 1.0 - out.overdispersion.p_value;
  } else if (fit.family == GLMFamily::Binomial) {
    out.overdispersion = out.pearson_fit;
  }
  return out;
}

}  // namespace pluss::subsp::stats::regression

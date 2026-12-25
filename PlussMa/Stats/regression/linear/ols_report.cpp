#include "pluss/subsp/stats/regression.h"

#include "../clean_rows.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"
#include "pluss/subsp/stats/distr.h"
#include "pluss/subsp/stats/tails.h"
#include "pluss/subsp/stats/ts.h"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace pluss::subsp::stats::regression {
namespace dg = pluss::subsp::stats::diagnostics;

namespace {
using pluss::Series;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
double scalar_(const Series& x) { return x.to(pluss::ScalarType::Float64).reshape({1}).host<double>().front(); }
}  // namespace

OLSReport ols_report(const OLSFitResult& fit, const Series& y, const Series& x, const OLSOptions& options,
                     const OLSReportOptions& report_options, pluss::Config cfg) {
  const char* op = "subsp::stats::regression::ols_report";
  PLUSS_CHECK(fit.coefficients.defined() && fit.residuals.defined(), std::string(op) + ": the fit is empty");
  PLUSS_CHECK(report_options.ljung_lags >= 1 && report_options.reset_power >= 2, std::string(op) + ": lags must be at least 1 and reset_power at least 2");
  const auto rows = detail::used_rows(y, x, options.weights, pluss::series::undefined(), op);
  PLUSS_CHECK(rows.n == fit.nobs, std::string(op) + ": y, x and options do not give the rows of the fit");
  PLUSS_CHECK(options.add_intercept == fit.has_intercept, std::string(op) + ": add_intercept differs from the fit");
  const std::int64_t n = rows.n;
  const auto f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(rows.x.platform());
  const Series design = options.add_intercept ? pluss::series::ones({n, 1}, f64).unite({rows.x}, 1) : rows.x;
  const std::int64_t k = design.sizes()[1];
  PLUSS_CHECK(k == fit.k_params, std::string(op) + ": x does not have the columns of the fit");

  // Weighted least squares is least squares on the rows scaled by the square roots of the weights. Influence and RESET are read on the
  // scaled rows; the tests of the errors use the scaled residuals against the unscaled design, which keeps its column of ones.
  const Series root = rows.weight.sqrt();
  const Series scaled_design = design.mul(root.reshape({n, 1}));
  const Series scaled_y = rows.y.mul(root);
  const Series residual = fit.residuals.to(f64.platform, f64.dtype).reshape({n}).mul(root);

  dg::InfluenceOptions io;
  io.scale = fit.mse;
  io.rank = fit.rank;
  io.rcond = options.rcond;
  const auto inf = dg::influence(scaled_design, residual, io, cfg);

  OLSReport out;
  out.nobs = n;
  out.coefficient_names = fit.coefficient_names;
  out.leverage = inf.leverage;
  out.standardized_residuals = inf.standardized;
  out.studentized_residuals = inf.studentized;
  out.cooks_distance = inf.cooks_distance;
  out.dffits = inf.dffits;
  out.max_cooks_distance = scalar_(inf.cooks_distance.max());

  // Intervals at the rows themselves. The variance of a fitted mean is mse * leverage / weight; a new response adds mse / weight.
  const double dof = static_cast<double>(fit.df_resid);
  PLUSS_CHECK(dof > 0.0, std::string(op) + ": the fit has no residual degrees of freedom");
  const Series quantile = pluss::subsp::stats::distr::icdf(pluss::subsp::stats::distr::dst::Kind::StudentT, pluss::make_series(std::vector<double>{1.0 - 0.5 * fit.alpha}, {1}, f64), {dof, 0.0, 1.0});
  const double tcrit = scalar_(quantile);
  const Series mean_se = inf.leverage.div(rows.weight).mul(fit.mse).sqrt();
  const Series pred_se = inf.leverage.add(1.0).div(rows.weight).mul(fit.mse).sqrt();
  const Series fitted = fit.fitted_values.to(f64.platform, f64.dtype).reshape({n});
  out.mean_lower = fitted.sub(mean_se.mul(tcrit));
  out.mean_upper = fitted.add(mean_se.mul(tcrit));
  out.predict_lower = fitted.sub(pred_se.mul(tcrit));
  out.predict_upper = fitted.add(pred_se.mul(tcrit));

  out.vif = dg::variance_inflation(design, options.rcond, cfg);
  // Coefficient times the standard deviation of its predictor over that of the response (weighted rows count as repeated).
  {
    const Series sd_y = rows.y.std(true);
    const Series sd_x = rows.x.std(0, true);
    const Series beta = fit.coefficients.to(f64.platform, f64.dtype).reshape({k});
    const Series slopes = options.add_intercept ? beta.slice(0, 1, k) : beta;
    const Series standardized = slopes.mul(sd_x).div(sd_y);
    out.standardized_coefficients = options.add_intercept
        ? pluss::series::full({1}, kNaN, f64).unite({standardized}, 0)
        : standardized;
  }

  if (k > (options.add_intercept ? 1 : 0)) {
    out.breusch_pagan = dg::breusch_pagan(residual, design, true, options.rcond, cfg);
    out.white = dg::white_test(residual, design, options.rcond, cfg);
  } else {
    out.breusch_pagan = dg::TestResult{kNaN, kNaN, kNaN, kNaN, kNaN, kNaN, kNaN};
    out.white = out.breusch_pagan;
  }
  out.reset = dg::reset_test(scaled_y, scaled_design, report_options.reset_power, options.rcond, cfg);
  out.breusch_godfrey = dg::breusch_godfrey(residual, design, report_options.lags, options.rcond, cfg);

  pluss::subsp::stats::ts::LjungBoxOptions lb;
  lb.lags = {report_options.ljung_lags};
  lb.model_df = 0;
  const auto lbr = pluss::subsp::stats::ts::ljung_box(residual, lb, cfg);
  out.ljung_box.statistic = scalar_(lbr.stat);
  out.ljung_box.df = scalar_(lbr.dof);
  out.ljung_box.p_value = scalar_(lbr.pvalue);
  out.ljung_box.f_statistic = out.ljung_box.f_df_num = out.ljung_box.f_df_den = out.ljung_box.f_p_value = kNaN;

  const Series loo = residual.div(inf.leverage.mul(-1.0).add(1.0));
  out.press = scalar_(loo.pow(2.0).sum());
  out.predicted_rsquared = fit.sst > 0.0 ? 1.0 - out.press / fit.sst : kNaN;
  return out;
}

}  // namespace pluss::subsp::stats::regression

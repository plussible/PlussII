#pragma once

#include "pluss/codem/codem.h"
#include "pluss/subsp/stats/diagnostics.h"

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace pluss::subsp::stats::regression {

enum class OLSCovarianceType : std::uint8_t {
  Nonrobust = 0,
  HC0 = 1,   // heteroskedasticity-robust sandwich, squared residuals as they are
  HC1 = 2,   // HC0 times n / (n - rank), the small-sample correction
  HC2 = 3,   // squared residuals divided by 1 - h, h the leverage of the row
  HC3 = 4,   // squared residuals divided by (1 - h) squared; the most cautious for small samples
};

struct OLSOptions {
  double alpha = 0.05;
  bool add_intercept = true;
  bool drop_missing = true;
  double rcond = 1e-12;
  // Case weights (length n, finite and non-negative) give weighted least squares: row i counts weights[i] times in the sums of squares.
  // A row of weight zero is not used and is counted in `dropped_observations`. Undefined means every weight is 1.
  pluss::codem::Series weights = pluss::series::undefined();
  std::string response_name = "y";
  std::vector<std::string> predictor_names{};
  OLSCovarianceType covariance = OLSCovarianceType::Nonrobust;
};

enum class GLMFamily : std::uint8_t {
  Normal = 0,
  Binomial = 1,
  Poisson = 2,
};

enum class GLMLink : std::uint8_t {
  Canonical = 0,
  Identity = 1,
  Log = 2,
  Logit = 3,
};

enum class GLMPredictionType : std::uint8_t {
  Mean = 0,
  Linear = 1,
};

struct GLMOptions {
  GLMFamily family = GLMFamily::Normal;
  GLMLink link = GLMLink::Canonical;
  double alpha = 0.05;
  bool add_intercept = true;
  bool drop_missing = true;
  double rcond = 1e-12;
  std::int64_t max_iter = 200;
  double tol = 1e-8;
  // Case weights (length n, finite and non-negative) multiply each observation's contribution to the likelihood; a row of weight zero is
  // not used and is counted in `dropped_observations`. The offset (length n) is a known term added to the linear predictor, for example
  // the log of the exposure in a Poisson rate model. Both are undefined by default.
  pluss::codem::Series weights = pluss::series::undefined();
  pluss::codem::Series offset = pluss::series::undefined();
  std::string response_name = "y";
  std::vector<std::string> predictor_names{};
};

enum class QuantileCovariance : std::uint8_t {
  Robust = 0,  // heteroskedasticity-robust sandwich (default)
  Iid = 1,     // errors assumed independent of the predictors
};

struct QuantileOptions {
  double tau = 0.5;
  QuantileCovariance covariance = QuantileCovariance::Robust;
  double alpha = 0.05;
  bool add_intercept = true;
  bool drop_missing = true;
  double rcond = 1e-12;
  std::int64_t max_iter = 500;
  double tol = 1e-7;
  double eps = 1e-6;
  // Case weights (length n, finite and non-negative): row i counts weights[i] times in the check-function loss, the density estimate and
  // the covariance, as if it were repeated. A row of weight zero is not used and is counted in `dropped_observations`.
  pluss::codem::Series weights = pluss::series::undefined();
  std::string response_name = "y";
  std::vector<std::string> predictor_names{};
};

struct PolyOptions {
  std::int64_t degree = 2;
  bool add_intercept = true;
  bool include_cross = false;
  bool drop_missing = true;
  double rcond = 1e-12;
  double alpha = 0.05;
  pluss::codem::Series weights = pluss::series::undefined();  // case weights, as for OLSOptions
  std::string response_name = "y";
  std::vector<std::string> predictor_names{};
};

struct CODEM_API OLSFitResult {
  pluss::codem::Series coefficients = pluss::series::undefined();   // [k]
  pluss::codem::Series std_errors = pluss::series::undefined();     // [k]
  pluss::codem::Series t_values = pluss::series::undefined();       // [k]
  pluss::codem::Series p_values = pluss::series::undefined();       // [k]
  pluss::codem::Series conf_int = pluss::series::undefined();       // [k,2]
  pluss::codem::Series covariance = pluss::series::undefined();     // [k,k]
  pluss::codem::Series fitted_values = pluss::series::undefined();  // [n]
  pluss::codem::Series residuals = pluss::series::undefined();      // [n]

  std::int64_t nobs = 0;
  std::int64_t rank = 0;
  std::int64_t k_params = 0;
  std::int64_t num_predictors = 0;
  std::int64_t dropped_observations = 0;
  std::int64_t df_model = 0;
  std::int64_t df_resid = 0;

  double alpha = 0.05;
  double mse = 0.0;
  double rmse = 0.0;
  double sse = 0.0;
  double ssr = 0.0;
  double sst = 0.0;
  double rsquared = 0.0;
  double adj_rsquared = 0.0;
  double f_stat = 0.0;
  double f_pvalue = 1.0;
  double log_likelihood = 0.0;
  double aic = 0.0;
  double bic = 0.0;
  double durbin_watson = 0.0;
  double omnibus = 0.0;
  double omnibus_pvalue = 1.0;
  double jarque_bera = 0.0;
  double jarque_bera_pvalue = 1.0;
  double skewness = 0.0;
  double kurtosis = 3.0;
  double condition_number = 0.0;
  double smallest_eig = 0.0;

  bool has_intercept = true;
  OLSCovarianceType covariance_type = OLSCovarianceType::Nonrobust;
  std::string response_name = "y";
  std::vector<std::string> coefficient_names{};
  std::vector<std::string> warnings{};
};

struct CODEM_API GLMFitResult {
  pluss::codem::Series coefficients = pluss::series::undefined();   // [k]
  pluss::codem::Series std_errors = pluss::series::undefined();     // [k]
  pluss::codem::Series z_values = pluss::series::undefined();       // [k]
  pluss::codem::Series p_values = pluss::series::undefined();       // [k]
  pluss::codem::Series conf_int = pluss::series::undefined();       // [k,2]
  pluss::codem::Series covariance = pluss::series::undefined();     // [k,k]
  pluss::codem::Series fitted_values = pluss::series::undefined();  // [n]
  pluss::codem::Series linear_predictor = pluss::series::undefined(); // [n]
  pluss::codem::Series residuals = pluss::series::undefined();      // [n]

  std::int64_t nobs = 0;
  std::int64_t rank = 0;
  std::int64_t k_params = 0;
  std::int64_t num_predictors = 0;
  std::int64_t dropped_observations = 0;
  std::int64_t df_model = 0;
  std::int64_t df_resid = 0;
  std::int64_t iterations = 0;

  double alpha = 0.05;
  double dispersion = 1.0;
  double deviance = 0.0;
  double null_deviance = 0.0;
  double log_likelihood = 0.0;
  double aic = 0.0;
  double bic = 0.0;
  double pseudo_rsquared = 0.0;
  double condition_number = 0.0;
  bool converged = false;

  bool has_intercept = true;
  GLMFamily family = GLMFamily::Normal;
  GLMLink link = GLMLink::Canonical;
  std::string response_name = "y";
  std::vector<std::string> coefficient_names{};
  std::vector<std::string> warnings{};
};

struct CODEM_API QuantileFitResult {
  pluss::codem::Series coefficients = pluss::series::undefined();   // [k]
  pluss::codem::Series std_errors = pluss::series::undefined();     // [k]
  pluss::codem::Series t_values = pluss::series::undefined();       // [k]
  pluss::codem::Series p_values = pluss::series::undefined();       // [k]
  pluss::codem::Series conf_int = pluss::series::undefined();       // [k,2]
  pluss::codem::Series covariance = pluss::series::undefined();     // [k,k]
  pluss::codem::Series fitted_values = pluss::series::undefined();  // [n]
  pluss::codem::Series residuals = pluss::series::undefined();      // [n]

  std::int64_t nobs = 0;
  std::int64_t rank = 0;
  std::int64_t k_params = 0;
  std::int64_t num_predictors = 0;
  std::int64_t dropped_observations = 0;
  std::int64_t df_model = 0;
  std::int64_t df_resid = 0;
  std::int64_t iterations = 0;

  double tau = 0.5;
  double alpha = 0.05;
  double objective = 0.0;
  double objective_null = 0.0;
  double pseudo_rsquared = 0.0;
  double residual_density0 = 0.0;
  bool converged = false;

  bool has_intercept = true;
  std::string response_name = "y";
  std::vector<std::string> coefficient_names{};
  std::vector<std::string> warnings{};
};

struct CODEM_API PolyFitResult {
  OLSFitResult ols{};
  std::int64_t degree = 2;
  bool include_cross = false;
  std::vector<std::string> base_predictor_names{};
};


struct OLSReportOptions {
  std::int64_t lags = 1;          // lags of the Breusch-Godfrey test
  std::int64_t ljung_lags = 10;   // lags of the Ljung-Box test of the residuals
  std::int64_t reset_power = 3;   // highest power of the fitted values in the RESET test
};

// What ols_report finds beyond the summary. Per-row Series have one value per row that the fit used (rows dropped for missing values or
// zero weight are not in them), in the order of the input.
struct OLSReport {
  pluss::codem::Series leverage = pluss::series::undefined();
  pluss::codem::Series standardized_residuals = pluss::series::undefined();
  pluss::codem::Series studentized_residuals = pluss::series::undefined();
  pluss::codem::Series cooks_distance = pluss::series::undefined();
  pluss::codem::Series dffits = pluss::series::undefined();
  pluss::codem::Series mean_lower = pluss::series::undefined();      // confidence interval of the fitted mean of each row
  pluss::codem::Series mean_upper = pluss::series::undefined();
  pluss::codem::Series predict_lower = pluss::series::undefined();   // prediction interval of a new response at the row's predictors
  pluss::codem::Series predict_upper = pluss::series::undefined();
  pluss::codem::Series vif = pluss::series::undefined();                       // [k] variance inflation factor of each coefficient
  pluss::codem::Series standardized_coefficients = pluss::series::undefined(); // [k] change in sd of y per sd of the predictor; NaN for the constant
  pluss::subsp::stats::diagnostics::TestResult breusch_pagan{};
  pluss::subsp::stats::diagnostics::TestResult white{};
  pluss::subsp::stats::diagnostics::TestResult reset{};
  pluss::subsp::stats::diagnostics::TestResult breusch_godfrey{};
  pluss::subsp::stats::diagnostics::TestResult ljung_box{};
  double press = 0.0;               // sum of the squared leave-one-out residuals
  double predicted_rsquared = 0.0;  // 1 - press / sst
  double max_cooks_distance = 0.0;
  std::int64_t nobs = 0;
  std::vector<std::string> coefficient_names{};
};

struct GLMReport {
  pluss::codem::Series pearson_residuals = pluss::series::undefined();
  pluss::codem::Series deviance_residuals = pluss::series::undefined();
  pluss::codem::Series leverage = pluss::series::undefined();
  pluss::codem::Series standardized_residuals = pluss::series::undefined();  // Pearson residual / sqrt(dispersion * (1 - leverage))
  pluss::codem::Series cooks_distance = pluss::series::undefined();
  pluss::codem::Series wald_chi2 = pluss::series::undefined();                // [k] squared z of each coefficient
  pluss::codem::Series wald_p_values = pluss::series::undefined();           // [k]
  pluss::codem::Series vif = pluss::series::undefined();                      // [k]
  pluss::subsp::stats::diagnostics::TestResult likelihood_ratio{};  // the model against the model with only a constant
  pluss::subsp::stats::diagnostics::TestResult pearson_fit{};       // Pearson chi-square against chi-square on the residual degrees of freedom
  pluss::subsp::stats::diagnostics::TestResult deviance_fit{};      // deviance against chi-square on the residual degrees of freedom
  pluss::subsp::stats::diagnostics::TestResult overdispersion{};    // Poisson: Cameron-Trivedi; binomial: Pearson chi-square, upper tail
  double pearson_chi2 = 0.0;
  double dispersion_ratio = 0.0;  // Pearson chi-square / residual degrees of freedom
  double max_cooks_distance = 0.0;
  std::int64_t nobs = 0;
  std::vector<std::string> coefficient_names{};
};

CODEM_API OLSFitResult ols_fit(const pluss::codem::Series& y,
                               const pluss::codem::Series& x,
                               const OLSOptions& options = {},
                               pluss::codem::Config cfg = {});

CODEM_API pluss::codem::Series ols_predict(const OLSFitResult& fit,
                                           const pluss::codem::Series& x,
                                           pluss::codem::Config cfg = {});

CODEM_API std::string ols_summary(const OLSFitResult& fit);

CODEM_API std::ostream& print_ols_summary(std::ostream& os, const OLSFitResult& fit);

CODEM_API GLMFitResult glm_fit(const pluss::codem::Series& y,
                               const pluss::codem::Series& x,
                               const GLMOptions& options = {},
                               pluss::codem::Config cfg = {});

CODEM_API pluss::codem::Series glm_predict(const GLMFitResult& fit,
                                           const pluss::codem::Series& x,
                                           GLMPredictionType type = GLMPredictionType::Mean,
                                           pluss::codem::Config cfg = {});

// As above for a fit made with an offset: `offset` (one value per row of `x`) is added to the linear predictor before the inverse link.
CODEM_API pluss::codem::Series glm_predict(const GLMFitResult& fit,
                                           const pluss::codem::Series& x,
                                           const pluss::codem::Series& offset,
                                           GLMPredictionType type = GLMPredictionType::Mean,
                                           pluss::codem::Config cfg = {});


// Diagnostics of a least-squares fit. Give the same y, x and options that made the fit.
CODEM_API OLSReport ols_report(const OLSFitResult& fit,
                               const pluss::codem::Series& y,
                               const pluss::codem::Series& x,
                               const OLSOptions& options = {},
                               const OLSReportOptions& report_options = {},
                               pluss::codem::Config cfg = {});

// Diagnostics of a generalised linear fit. Give the same y, x and options that made the fit.
CODEM_API GLMReport glm_report(const GLMFitResult& fit,
                               const pluss::codem::Series& y,
                               const pluss::codem::Series& x,
                               const GLMOptions& options = {},
                               pluss::codem::Config cfg = {});

CODEM_API std::string glm_summary(const GLMFitResult& fit);

CODEM_API std::ostream& print_glm_summary(std::ostream& os, const GLMFitResult& fit);

CODEM_API QuantileFitResult quantile_fit(const pluss::codem::Series& y,
                                         const pluss::codem::Series& x,
                                         const QuantileOptions& options = {},
                                         pluss::codem::Config cfg = {});

CODEM_API pluss::codem::Series quantile_predict(const QuantileFitResult& fit,
                                                const pluss::codem::Series& x,
                                                pluss::codem::Config cfg = {});

CODEM_API std::string quantile_summary(const QuantileFitResult& fit);

CODEM_API std::ostream& print_quantile_summary(std::ostream& os, const QuantileFitResult& fit);

CODEM_API pluss::codem::Series poly_expand(const pluss::codem::Series& x,
                                           std::int64_t degree,
                                           bool include_cross = false,
                                           pluss::codem::Config cfg = {});

CODEM_API PolyFitResult poly_fit(const pluss::codem::Series& y,
                                 const pluss::codem::Series& x,
                                 const PolyOptions& options = {},
                                 pluss::codem::Config cfg = {});

CODEM_API pluss::codem::Series poly_predict(const PolyFitResult& fit,
                                            const pluss::codem::Series& x,
                                            pluss::codem::Config cfg = {});

CODEM_API std::string poly_summary(const PolyFitResult& fit);

CODEM_API std::ostream& print_poly_summary(std::ostream& os, const PolyFitResult& fit);

} // namespace pluss::subsp::stats::regression

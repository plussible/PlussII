#pragma once

// Diagnostics of a fitted linear model: which rows pull the fit, whether the predictors are entangled, and whether the errors have the
// shape the standard errors assume. Every function takes the design matrix and the residuals, not a fit, so the same call serves
// least squares, a generalised linear model (pass the weights and the Pearson residuals) or a model fitted elsewhere.
//
// The design matrix is the one that was fitted, intercept column included.

#include "pluss/codem/codem.h"

#include <cstdint>
#include <limits>

namespace pluss::subsp::stats::diagnostics {

// A hypothesis test. The chi-square form is `statistic`, `df`, `p_value`; the F form of the same hypothesis is `f_statistic` with its
// two degrees of freedom. A field that the test does not have is NaN.
struct TestResult {
  double statistic = 0.0;
  double df = 0.0;
  double p_value = 1.0;
  double f_statistic = 0.0;
  double f_df_num = 0.0;
  double f_df_den = 0.0;
  double f_p_value = 1.0;
};

struct InfluenceOptions {
  // Weights of the rows in the fit (length n, non-negative): the hat values are those of the design with row i scaled by the square
  // root of weights[i]. Undefined means every weight is 1.
  pluss::codem::Series weights = pluss::series::undefined();
  // The variance of a residual before the leverage correction. NaN means the sum of the squared residuals divided by the residual
  // degrees of freedom; give 1 for a model whose dispersion is fixed, such as a Poisson or binomial model.
  double scale = std::numeric_limits<double>::quiet_NaN();
  // Rank of the design. 0 means the numerical rank of the weighted design.
  std::int64_t rank = 0;
  // Singular values below rcond * max(rows, columns) * the largest are treated as zero.
  double rcond = 1e-12;
};

struct Influence {
  pluss::codem::Series leverage = pluss::series::undefined();       // [n] diagonal of the hat matrix
  pluss::codem::Series standardized = pluss::series::undefined();   // [n] residual / sqrt(scale * (1 - leverage))
  pluss::codem::Series studentized = pluss::series::undefined();    // [n] as above, with the scale left out of the row's own residual
  pluss::codem::Series cooks_distance = pluss::series::undefined(); // [n]
  pluss::codem::Series dffits = pluss::series::undefined();         // [n] studentized * sqrt(leverage / (1 - leverage))
  double scale = 0.0;                                                // the scale that was used
  std::int64_t rank = 0;                                             // the rank that was used
};

// Durbin-Watson statistic of the residuals in their order: the sum of squared successive differences over the sum of squares. Near 2 means
// no first-order correlation; toward 0, positive correlation; toward 4, negative. NaN for fewer than two residuals or all zero.
CODEM_API double durbin_watson(const pluss::codem::Series& residuals, pluss::codem::Config cfg = {});

// The diagonal of the hat matrix of the (weighted) design: how far each row's own response moves its fitted value.
CODEM_API pluss::codem::Series hat_values(const pluss::codem::Series& design,
                                          const InfluenceOptions& options = {},
                                          pluss::codem::Config cfg = {});

// Leverage, standardised and studentised residuals, Cook's distance and DFFITS. `residuals` must already be on the scale where
// variance is `scale * (1 - leverage)`: for weighted least squares multiply each residual by the square root of its weight; for a
// generalised linear model give the Pearson residuals.
CODEM_API Influence influence(const pluss::codem::Series& design,
                              const pluss::codem::Series& residuals,
                              const InfluenceOptions& options = {},
                              pluss::codem::Config cfg = {});

// Variance inflation factor of each column of the design: 1 / (1 - R^2) of that column regressed on the others (R^2 about the mean when
// the other columns hold a constant, about zero when they do not). The constant column gets a factor too; read the others.
CODEM_API pluss::codem::Series variance_inflation(const pluss::codem::Series& design, double rcond = 1e-12, pluss::codem::Config cfg = {});

// Breusch-Pagan test that the variance of the errors does not depend on the columns of `design`. With `studentize` (the default) the
// statistic is n * R^2 of the squared residuals on the design, which does not assume normal errors; without it, the original form that
// does (half the explained sum of squares of the scaled squared residuals).
CODEM_API TestResult breusch_pagan(const pluss::codem::Series& residuals,
                                   const pluss::codem::Series& design,
                                   bool studentize = true,
                                   double rcond = 1e-12,
                                   pluss::codem::Config cfg = {});

// White test: Breusch-Pagan with the design extended by its squares and cross products, so that it detects any smooth dependence of
// the variance on the columns, not only a linear one.
CODEM_API TestResult white_test(const pluss::codem::Series& residuals,
                                const pluss::codem::Series& design,
                                double rcond = 1e-12,
                                pluss::codem::Config cfg = {});

// Ramsey RESET test of the form of the model: `y` is fitted on `design`, then on the design plus the fitted values raised to the
// powers 2 to `power`; the F test asks whether those extra terms add anything.
CODEM_API TestResult reset_test(const pluss::codem::Series& y,
                                const pluss::codem::Series& design,
                                std::int64_t power = 3,
                                double rcond = 1e-12,
                                pluss::codem::Config cfg = {});

// Breusch-Godfrey test that the residuals are not correlated with their own first `lags` lags: the residuals are regressed on the design
// and the lagged residuals (missing early lags count as zero), and n * R^2 is compared with chi-square on `lags` degrees of freedom.
CODEM_API TestResult breusch_godfrey(const pluss::codem::Series& residuals,
                                     const pluss::codem::Series& design,
                                     std::int64_t lags = 1,
                                     double rcond = 1e-12,
                                     pluss::codem::Config cfg = {});

}  // namespace pluss::subsp::stats::diagnostics

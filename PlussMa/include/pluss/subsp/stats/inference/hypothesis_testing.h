#pragma once

#include "pluss/subsp/stats/ts.h"

#include <cstdint>

namespace pluss::subsp::stats::inference::hypothesis {

enum class Tail : std::uint8_t {
  Both = 0,
  Left = 1,
  Right = 2,
};

// How a p-value is computed where both an exact and an asymptotic form exist (the rank tests and the Kolmogorov-Smirnov tests).
// Auto uses the exact distribution for small samples and the normal / Kolmogorov approximation otherwise; Exact and Approximate force
// one or the other. The thresholds for Auto are in the documentation of each test.
enum class PValueMethod : std::uint8_t {
  Auto = 0,
  Exact = 1,
  Approximate = 2,
};

struct TestOptions {
  double alpha = 0.05;
  Tail tail = Tail::Both;
  PValueMethod method = PValueMethod::Auto;
};

struct TTest2Options {
  double alpha = 0.05;
  Tail tail = Tail::Both;
  bool equal_variance = true;
};

struct TestDecision {
  double stat = 0.0;
  double pvalue = 1.0;
  double critical = 0.0;
  bool reject = false;
};

struct TTestResult : TestDecision {
  double dof = 0.0;
  double mean = 0.0;
  double null_mean = 0.0;
  double std_err = 0.0;
  pluss::codem::Series ci = pluss::series::undefined(); // [2]
  std::int64_t effective_n = 0;
};

struct TTest2Result : TestDecision {
  double dof = 0.0;
  double mean_x = 0.0;
  double mean_y = 0.0;
  double std_err = 0.0;
  bool equal_variance = true;
  pluss::codem::Series ci = pluss::series::undefined(); // [2], CI of mean_x - mean_y
  std::int64_t effective_nx = 0;
  std::int64_t effective_ny = 0;
};

struct ZTestResult : TestDecision {
  double mean = 0.0;
  double null_mean = 0.0;
  double sigma = 1.0;
  double std_err = 0.0;
  pluss::codem::Series ci = pluss::series::undefined(); // [2]
  std::int64_t effective_n = 0;
};

struct VarTestResult : TestDecision {
  double dof = 0.0;
  double sample_variance = 0.0;
  double null_variance = 0.0;
  pluss::codem::Series ci = pluss::series::undefined(); // [2], CI of variance
  std::int64_t effective_n = 0;
};

struct VarTest2Result : TestDecision {
  double dof1 = 0.0;
  double dof2 = 0.0;
  double var_x = 0.0;
  double var_y = 0.0;
  pluss::codem::Series ci = pluss::series::undefined(); // [2], CI of var_x / var_y
  std::int64_t effective_nx = 0;
  std::int64_t effective_ny = 0;
};

struct RankSumResult : TestDecision {
  double rank_sum_x = 0.0;
  double u_stat = 0.0;
  std::int64_t effective_nx = 0;
  std::int64_t effective_ny = 0;
};

struct SignRankResult : TestDecision {
  double wplus = 0.0;
  double wminus = 0.0;
  std::int64_t effective_n = 0;
};

struct SignTestResult : TestDecision {
  std::int64_t positives = 0;
  std::int64_t negatives = 0;
  std::int64_t effective_n = 0;
};

struct KSTestResult : TestDecision {
  double d_plus = 0.0;
  double d_minus = 0.0;
  double mean0 = 0.0;
  double stddev0 = 1.0;
  std::int64_t effective_n = 0;
};

struct KSTest2Result : TestDecision {
  double d_plus = 0.0;
  double d_minus = 0.0;
  std::int64_t effective_nx = 0;
  std::int64_t effective_ny = 0;
};

struct JBTestResult : TestDecision {
  double skewness = 0.0;
  double kurtosis = 3.0;
  std::int64_t effective_n = 0;
};

struct Anova1WOptions {
  double alpha = 0.05;
  bool drop_missing = true;
};

struct Anova1WResult : TestDecision {
  double dof_between = 0.0;
  double dof_within = 0.0;
  double ss_between = 0.0;
  double ss_within = 0.0;
  double ms_between = 0.0;
  double ms_within = 0.0;
  std::int64_t groups = 0;
  std::int64_t effective_n = 0;
  pluss::codem::Series group_means = pluss::series::undefined(); // [k]
  pluss::codem::Series group_counts = pluss::series::undefined(); // [k]
};

struct ChiGofOptions {
  double alpha = 0.05;
  double ddof = 0.0;
  bool normalize_expected = true;
};

struct ChiGofResult : TestDecision {
  double dof = 0.0;
  double total_count = 0.0;
  std::int64_t bins = 0;
  pluss::codem::Series expected = pluss::series::undefined(); // [k]
};

struct ChiIndepResult : TestDecision {
  double dof = 0.0;
  std::int64_t rows = 0;
  std::int64_t cols = 0;
  pluss::codem::Series expected = pluss::series::undefined(); // [r,c]
};


struct BinomTestOptions {
  double alpha = 0.05;
  double null_proportion = 0.5;  // the probability of a success under the null hypothesis
  Tail tail = Tail::Both;        // Right: the true probability is above the null; Left: below
};

// The share of successes with its Wilson score interval at confidence 1 - alpha, and the exact test of the null proportion.
struct BinomTestResult : TestDecision {
  double estimate = 0.0;
  double lower = 0.0;
  double upper = 0.0;
};

struct FisherOptions {
  double alpha = 0.05;
  Tail tail = Tail::Both;  // Right: the odds ratio is above 1 (the first cell is larger than independence gives)
};

struct FisherResult : TestDecision {
  double odds_ratio = 0.0;  // a * d / (b * c) of the table, infinite when b * c is 0
};

struct SymmetryOptions {
  double alpha = 0.05;
  // A continuity correction of one for the two-by-two case (McNemar). With equal off-diagonal counts the statistic is 0 either way.
  bool correction = true;
};

// Whether the counts above the diagonal of a square table match those below it: McNemar for two categories, Bowker for more.
struct SymmetryResult : TestDecision {
  double dof = 0.0;
};

struct KappaOptions {
  double alpha = 0.05;
  enum class Weights : std::uint8_t { None = 0, Linear = 1, Quadratic = 2 } weights = Weights::None;
};

struct KappaResult {
  double kappa = 0.0;
  double std_error = 0.0;       // large-sample standard error under the observed table (unweighted kappa only, else NaN)
  double null_std_error = 0.0;  // standard error when the raters agree only by chance (unweighted kappa only, else NaN)
  double z = 0.0;               // kappa / null_std_error
  double pvalue = 1.0;          // two-sided, from z
  double lower = 0.0;           // kappa -/+ z(1 - alpha / 2) * std_error
  double upper = 0.0;
  double observed_agreement = 0.0;
  double chance_agreement = 0.0;
};

// D'Agostino-Pearson omnibus test and the Jarque-Bera test of normality, from the skewness and kurtosis of the sample.
struct NormalTestResult : TestDecision {  // stat and pvalue are the omnibus test's
  double skewness = 0.0;
  double kurtosis = 3.0;
  double jarque_bera = 0.0;
  double jarque_bera_pvalue = 1.0;
  std::int64_t effective_n = 0;
};

using ArchLmOptions = ::pluss::subsp::stats::ts::ArchLmOptions;
using ArchLmResult = ::pluss::subsp::stats::ts::ArchLmResult;

using AdfModel = ::pluss::subsp::stats::ts::AdfModel;
using AdfOptions = ::pluss::subsp::stats::ts::AdfOptions;
using AdfResult = ::pluss::subsp::stats::ts::AdfResult;

using KpssOptions = ::pluss::subsp::stats::ts::KpssOptions;
using KpssResult = ::pluss::subsp::stats::ts::KpssResult;

using DmLoss = ::pluss::subsp::stats::ts::DmLoss;
using DmTail = ::pluss::subsp::stats::ts::DmTail;
using DmOptions = ::pluss::subsp::stats::ts::DmOptions;
using DmResult = ::pluss::subsp::stats::ts::DmResult;

CODEM_API ArchLmResult arch_lm(const pluss::codem::Series& x,
                               const ArchLmOptions& options = {},
                               pluss::codem::Config cfg = {});

CODEM_API AdfResult adf_test(const pluss::codem::Series& y,
                             const AdfOptions& options = {},
                             pluss::codem::Config cfg = {});

CODEM_API KpssResult kpss_test(const pluss::codem::Series& y,
                               const KpssOptions& options = {},
                               pluss::codem::Config cfg = {});

CODEM_API DmResult dm_test(const pluss::codem::Series& err_a,
                           const pluss::codem::Series& err_b,
                           const DmOptions& options = {},
                           pluss::codem::Config cfg = {});

CODEM_API TTestResult ttest(const pluss::codem::Series& x,
                            double mean0 = 0.0,
                            const TestOptions& options = {},
                            pluss::codem::Config cfg = {});

CODEM_API TTestResult ttest_paired(const pluss::codem::Series& x,
                                   const pluss::codem::Series& y,
                                   const TestOptions& options = {},
                                   pluss::codem::Config cfg = {});

CODEM_API TTest2Result ttest2(const pluss::codem::Series& x,
                              const pluss::codem::Series& y,
                              const TTest2Options& options = {},
                              pluss::codem::Config cfg = {});

CODEM_API ZTestResult ztest(const pluss::codem::Series& x,
                            double mean0,
                            double sigma,
                            const TestOptions& options = {},
                            pluss::codem::Config cfg = {});

CODEM_API VarTestResult vartest(const pluss::codem::Series& x,
                                double variance0,
                                const TestOptions& options = {},
                                pluss::codem::Config cfg = {});

CODEM_API VarTest2Result vartest2(const pluss::codem::Series& x,
                                  const pluss::codem::Series& y,
                                  const TestOptions& options = {},
                                  pluss::codem::Config cfg = {});

CODEM_API RankSumResult ranksum(const pluss::codem::Series& x,
                                const pluss::codem::Series& y,
                                const TestOptions& options = {},
                                pluss::codem::Config cfg = {});

CODEM_API SignRankResult signrank(const pluss::codem::Series& x,
                                  double median0 = 0.0,
                                  const TestOptions& options = {},
                                  pluss::codem::Config cfg = {});

CODEM_API SignRankResult signrank(const pluss::codem::Series& x,
                                  const pluss::codem::Series& y,
                                  const TestOptions& options = {},
                                  pluss::codem::Config cfg = {});

CODEM_API SignTestResult signtest(const pluss::codem::Series& x,
                                  double median0 = 0.0,
                                  const TestOptions& options = {},
                                  pluss::codem::Config cfg = {});

CODEM_API SignTestResult signtest(const pluss::codem::Series& x,
                                  const pluss::codem::Series& y,
                                  const TestOptions& options = {},
                                  pluss::codem::Config cfg = {});

CODEM_API KSTestResult kstest(const pluss::codem::Series& x,
                              double mean0 = 0.0,
                              double stddev0 = 1.0,
                              const TestOptions& options = {},
                              pluss::codem::Config cfg = {});

CODEM_API KSTest2Result kstest2(const pluss::codem::Series& x,
                                const pluss::codem::Series& y,
                                const TestOptions& options = {},
                                pluss::codem::Config cfg = {});

CODEM_API JBTestResult jbtest(const pluss::codem::Series& x,
                              double alpha = 0.05,
                              pluss::codem::Config cfg = {});

CODEM_API Anova1WResult anova_1w(const pluss::codem::Series& y,
                                 const pluss::codem::Series& groups,
                                 const Anova1WOptions& options = {},
                                 pluss::codem::Config cfg = {});

CODEM_API VarTest2Result f_ratio(const pluss::codem::Series& x,
                                 const pluss::codem::Series& y,
                                 const TestOptions& options = {},
                                 pluss::codem::Config cfg = {});

CODEM_API ChiGofResult chisq_gof(const pluss::codem::Series& observed,
                                 const pluss::codem::Series& expected = pluss::series::undefined(),
                                 const ChiGofOptions& options = {},
                                 pluss::codem::Config cfg = {});

CODEM_API ChiIndepResult chisq_indep(const pluss::codem::Series& contingency,
                                     double alpha = 0.05,
                                     pluss::codem::Config cfg = {});

// Exact test that the probability of a success is `null_proportion`, from `successes` out of `trials`.
CODEM_API BinomTestResult binomtest(double successes, double trials, const BinomTestOptions& options = {});

// Fisher's exact test of a two-by-two table [[a, b], [c, d]] of counts.
CODEM_API FisherResult fisher_exact(double a, double b, double c, double d, const FisherOptions& options = {});

// Test of symmetry of a square [k, k] table of counts.
CODEM_API SymmetryResult symmetry_test(const pluss::codem::Series& table, const SymmetryOptions& options = {}, pluss::codem::Config cfg = {});

// Cohen's kappa of a square [k, k] table of counts (rows: first rater, columns: second rater), with its standard errors.
CODEM_API KappaResult cohen_kappa(const pluss::codem::Series& table, const KappaOptions& options = {}, pluss::codem::Config cfg = {});

CODEM_API NormalTestResult normaltest(const pluss::codem::Series& x, double alpha = 0.05, pluss::codem::Config cfg = {});


} // namespace pluss::subsp::stats::inference::hypothesis

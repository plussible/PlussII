// Tests of counts (binomial, Fisher, symmetry, kappa), the Wilson interval of a share, and the normality tests of a sample.
#include "pluss/subsp/stats/inference/confidence_intervals.h"
#include "pluss/subsp/stats/inference/hypothesis_testing.h"

#include "CodeM/core/Errors.h"
#include "pluss/subsp/stats/tails.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace pluss::subsp::stats::inference {
namespace {
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// A probability within this relative distance of the observed one counts as equally likely when the two-sided exact p-values are summed.
constexpr double kTieTolerance = 1e-7;

std::vector<double> square_counts_(const pluss::Series& table, std::int64_t& k, const char* op) {
  PLUSS_CHECK(table.defined() && table.sizes().size() == 2 && table.sizes()[0] == table.sizes()[1] && table.sizes()[0] >= 2,
              std::string(op) + ": the table must be square with at least two rows");
  k = table.sizes()[0];
  const auto v = table.to(pluss::pCPU, pluss::ScalarType::Float64).contiguous().reshape({-1}).items<double>();
  for (const double x : v) PLUSS_CHECK(std::isfinite(x) && x >= 0.0, std::string(op) + ": counts must be finite and not negative");
  return v;
}

double log_choose_(double n, double k) { return std::lgamma(n + 1.0) - std::lgamma(k + 1.0) - std::lgamma(n - k + 1.0); }

void decide_(hypothesis::TestDecision& t, double alpha) {
  t.critical = kNaN;
  t.reject = std::isfinite(t.pvalue) && t.pvalue < alpha;
}

void check_alpha_(double alpha, const char* op) { PLUSS_CHECK(std::isfinite(alpha) && alpha > 0.0 && alpha < 1.0, std::string(op) + ": alpha must be in (0, 1)"); }
}  // namespace

namespace interval {
Proportion wilson(double successes, double trials, double level) {
  const char* op = "subsp::stats::inference::interval::wilson";
  PLUSS_CHECK(std::isfinite(level) && level > 0.0 && level < 1.0, std::string(op) + ": level must be in (0, 1)");
  PLUSS_CHECK(successes >= 0.0 && successes <= trials, std::string(op) + ": successes must be between 0 and trials");
  Proportion out{kNaN, kNaN, kNaN};
  if (trials <= 0.0) return out;
  const double z = tails::normal_isf(0.5 * (1.0 - level));
  const double p = successes / trials, z2 = z * z;
  const double centre = (p + z2 / (2.0 * trials)) / (1.0 + z2 / trials);
  const double half = z * std::sqrt(p * (1.0 - p) / trials + z2 / (4.0 * trials * trials)) / (1.0 + z2 / trials);
  out.estimate = p;
  out.lower = std::max(0.0, centre - half);
  out.upper = std::min(1.0, centre + half);
  return out;
}
}  // namespace interval

namespace hypothesis {

BinomTestResult binomtest(double successes, double trials, const BinomTestOptions& options) {
  const char* op = "subsp::stats::inference::hypothesis::binomtest";
  check_alpha_(options.alpha, op);
  PLUSS_CHECK(trials >= 1.0 && successes >= 0.0 && successes <= trials && successes == std::floor(successes) && trials == std::floor(trials),
              std::string(op) + ": successes and trials must be whole numbers with 0 <= successes <= trials and trials >= 1");
  const double p0 = options.null_proportion;
  PLUSS_CHECK(std::isfinite(p0) && p0 >= 0.0 && p0 <= 1.0, std::string(op) + ": null_proportion must be in [0, 1]");
  const double k = successes, n = trials;
  const double greater = tails::binomial_sf(k, n, p0);       // P(X >= k)
  const double less = tails::binomial_sf(n - k, n, 1.0 - p0);  // P(X <= k), by the symmetry X -> n - X
  BinomTestResult out;
  out.stat = k;
  if (options.tail == Tail::Right) out.pvalue = greater;
  else if (options.tail == Tail::Left) out.pvalue = less;
  else {
    // Sum the probability of every outcome that is no more likely than the one observed.
    const auto log_pmf = [&](double i) {
      if (p0 <= 0.0) return i == 0.0 ? 0.0 : -std::numeric_limits<double>::infinity();
      if (p0 >= 1.0) return i == n ? 0.0 : -std::numeric_limits<double>::infinity();
      return log_choose_(n, i) + i * std::log(p0) + (n - i) * std::log1p(-p0);
    };
    const double seen = log_pmf(k);
    double total = 0.0;
    for (double i = 0.0; i <= n; i += 1.0) {
      const double l = log_pmf(i);
      if (l <= seen + std::log1p(kTieTolerance)) total += std::exp(l);
    }
    out.pvalue = std::min(1.0, total);
  }
  const auto ci = interval::wilson(k, n, 1.0 - options.alpha);
  out.estimate = ci.estimate;
  out.lower = ci.lower;
  out.upper = ci.upper;
  decide_(out, options.alpha);
  return out;
}

FisherResult fisher_exact(double a, double b, double c, double d, const FisherOptions& options) {
  const char* op = "subsp::stats::inference::hypothesis::fisher_exact";
  check_alpha_(options.alpha, op);
  for (const double x : {a, b, c, d}) PLUSS_CHECK(std::isfinite(x) && x >= 0.0 && x == std::floor(x), std::string(op) + ": counts must be whole numbers, not negative");
  const double total = a + b + c + d, marked = a + b, drawn = a + c;
  PLUSS_CHECK(total > 0.0, std::string(op) + ": the table is empty");
  FisherResult out;
  out.odds_ratio = (b * c > 0.0) ? (a * d) / (b * c) : (a * d > 0.0 ? std::numeric_limits<double>::infinity() : kNaN);
  out.stat = a;
  const double greater = tails::hypergeometric_sf(a, total, marked, drawn);      // P(X >= a)
  const double less = tails::hypergeometric_sf(b, total, marked, b + d);          // P(X <= a): the same event seen from the other column
  if (options.tail == Tail::Right) out.pvalue = greater;
  else if (options.tail == Tail::Left) out.pvalue = less;
  else {
    const auto log_pmf = [&](double i) { return log_choose_(marked, i) + log_choose_(total - marked, drawn - i) - log_choose_(total, drawn); };
    const double seen = log_pmf(a);
    double sum = 0.0;
    for (double i = std::max(0.0, drawn - (total - marked)); i <= std::min(marked, drawn); i += 1.0) {
      const double l = log_pmf(i);
      if (l <= seen + std::log1p(kTieTolerance)) sum += std::exp(l);
    }
    out.pvalue = std::min(1.0, sum);
  }
  decide_(out, options.alpha);
  return out;
}

SymmetryResult symmetry_test(const pluss::Series& table, const SymmetryOptions& options, pluss::Config) {
  const char* op = "subsp::stats::inference::hypothesis::symmetry_test";
  check_alpha_(options.alpha, op);
  std::int64_t k = 0;
  const auto v = square_counts_(table, k, op);
  double chi = 0.0, df = 0.0;
  for (std::int64_t i = 0; i < k; ++i)
    for (std::int64_t j = i + 1; j < k; ++j) {
      const double up = v[i * k + j], down = v[j * k + i], both = up + down;
      if (both <= 0.0) continue;
      const double gap = (k == 2 && options.correction) ? std::max(0.0, std::abs(up - down) - 1.0) : std::abs(up - down);
      chi += gap * gap / both;
      df += 1.0;
    }
  SymmetryResult out;
  out.dof = df > 0.0 ? df : kNaN;
  out.stat = df > 0.0 ? chi : kNaN;
  out.pvalue = df > 0.0 ? tails::chi2_sf(chi, df) : kNaN;
  decide_(out, options.alpha);
  return out;
}

KappaResult cohen_kappa(const pluss::Series& table, const KappaOptions& options, pluss::Config) {
  const char* op = "subsp::stats::inference::hypothesis::cohen_kappa";
  check_alpha_(options.alpha, op);
  std::int64_t K = 0;
  const auto v = square_counts_(table, K, op);
  double N = 0.0;
  for (const double x : v) N += x;
  PLUSS_CHECK(N > 0.0, std::string(op) + ": the table is empty");
  std::vector<double> row(K, 0.0), col(K, 0.0);
  for (std::int64_t i = 0; i < K; ++i)
    for (std::int64_t j = 0; j < K; ++j) { row[i] += v[i * K + j] / N; col[j] += v[i * K + j] / N; }
  KappaResult out;
  out.kappa = out.std_error = out.null_std_error = out.z = out.pvalue = out.lower = out.upper = kNaN;
  double po = 0.0, pe = 0.0;
  for (std::int64_t i = 0; i < K; ++i) { po += v[i * K + i] / N; pe += row[i] * col[i]; }
  out.observed_agreement = po;
  out.chance_agreement = pe;
  const auto weight = [&](std::int64_t r, std::int64_t c) {
    const double gap = static_cast<double>(r > c ? r - c : c - r);
    switch (options.weights) {
      case KappaOptions::Weights::Linear: return gap;
      case KappaOptions::Weights::Quadratic: return gap * gap;
      default: return r == c ? 0.0 : 1.0;
    }
  };
  double observed = 0.0, expected = 0.0;
  for (std::int64_t r = 0; r < K; ++r)
    for (std::int64_t c = 0; c < K; ++c) { observed += weight(r, c) * v[r * K + c] / N; expected += weight(r, c) * row[r] * col[c]; }
  out.kappa = expected > 0.0 ? 1.0 - observed / expected : kNaN;
  if (options.weights == KappaOptions::Weights::None && pe < 1.0) {
    // Fleiss, Cohen and Everitt (1969), "Large sample standard errors of kappa and weighted kappa", Psychological Bulletin 72, 323-327.
    double cross = 0.0;
    for (std::int64_t k = 0; k < K; ++k) cross += row[k] * col[k] * (row[k] + col[k]);
    out.null_std_error = std::sqrt(std::max(0.0, pe + pe * pe - cross)) / ((1.0 - pe) * std::sqrt(N));
    double diagonal = 0.0, off = 0.0;
    for (std::int64_t i = 0; i < K; ++i) {
      const double lead = (1.0 - pe) - (row[i] + col[i]) * (1.0 - po);
      diagonal += v[i * K + i] / N * lead * lead;
      for (std::int64_t j = 0; j < K; ++j) {
        if (i == j) continue;
        const double tilt = col[i] + row[j];
        off += v[i * K + j] / N * tilt * tilt;
      }
    }
    const double centre = po * pe - 2.0 * pe + po;
    const double variance = (diagonal + (1.0 - po) * (1.0 - po) * off - centre * centre) / (N * std::pow(1.0 - pe, 4));
    out.std_error = std::sqrt(std::max(0.0, variance));
    out.z = out.null_std_error > 0.0 ? out.kappa / out.null_std_error : kNaN;
    out.pvalue = std::isfinite(out.z) ? 2.0 * tails::normal_sf(std::abs(out.z)) : kNaN;
    const double zc = tails::normal_isf(0.5 * options.alpha);
    out.lower = out.kappa - zc * out.std_error;
    out.upper = out.kappa + zc * out.std_error;
  }
  return out;
}

NormalTestResult normaltest(const pluss::Series& x, double alpha, pluss::Config) {
  const char* op = "subsp::stats::inference::hypothesis::normaltest";
  check_alpha_(alpha, op);
  PLUSS_CHECK(x.defined(), std::string(op) + ": x is undefined");
  const auto data = x.to(pluss::pCPU, pluss::ScalarType::Float64).contiguous().reshape({-1}).items<double>();
  std::vector<double> v;
  for (const double a : data) if (std::isfinite(a)) v.push_back(a);
  const double nd = static_cast<double>(v.size());
  PLUSS_CHECK(nd >= 3.0, std::string(op) + ": at least three finite values are needed");
  double mean = 0.0;
  for (const double a : v) mean += a / nd;
  double m2 = 0.0, m3 = 0.0, m4 = 0.0;
  for (const double a : v) { const double d = a - mean; m2 += d * d / nd; m3 += d * d * d / nd; m4 += d * d * d * d / nd; }
  NormalTestResult out;
  out.effective_n = static_cast<std::int64_t>(v.size());
  out.stat = out.pvalue = out.jarque_bera = out.jarque_bera_pvalue = out.skewness = kNaN;
  out.kurtosis = kNaN;
  if (m2 <= 1e-14) { out.critical = kNaN; return out; }
  out.skewness = m3 / std::pow(m2, 1.5);
  out.kurtosis = m4 / (m2 * m2);
  out.jarque_bera = nd * (out.skewness * out.skewness + 0.25 * (out.kurtosis - 3.0) * (out.kurtosis - 3.0)) / 6.0;
  out.jarque_bera_pvalue = tails::chi2_sf(out.jarque_bera, 2.0);
  if (nd >= 8.0) {
    // D'Agostino (1970) for the skewness and Anscombe and Glynn (1983) for the kurtosis, each turned into a standard normal score.
    const double y_s = out.skewness * std::sqrt(((nd + 1.0) * (nd + 3.0)) / (6.0 * (nd - 2.0)));
    const double beta2 = 3.0 * (nd * nd + 27.0 * nd - 70.0) * (nd + 1.0) * (nd + 3.0) / ((nd - 2.0) * (nd + 5.0) * (nd + 7.0) * (nd + 9.0));
    const double w2 = -1.0 + std::sqrt(2.0 * (beta2 - 1.0));
    const double delta = 1.0 / std::sqrt(0.5 * std::log(w2));
    const double alpha_s = std::sqrt(2.0 / (w2 - 1.0));
    const double ys = (y_s == 0.0) ? 1.0 : y_s;
    const double z_skew = delta * std::log(ys / alpha_s + std::sqrt((ys / alpha_s) * (ys / alpha_s) + 1.0));
    const double expected = 3.0 * (nd - 1.0) / (nd + 1.0);
    const double var_b2 = 24.0 * nd * (nd - 2.0) * (nd - 3.0) / ((nd + 1.0) * (nd + 1.0) * (nd + 3.0) * (nd + 5.0));
    const double xk = (out.kurtosis - expected) / std::sqrt(var_b2);
    const double sqrt_beta1 = 6.0 * (nd * nd - 5.0 * nd + 2.0) / ((nd + 7.0) * (nd + 9.0)) * std::sqrt(6.0 * (nd + 3.0) * (nd + 5.0) / (nd * (nd - 2.0) * (nd - 3.0)));
    const double a_k = 6.0 + 8.0 / sqrt_beta1 * (2.0 / sqrt_beta1 + std::sqrt(1.0 + 4.0 / (sqrt_beta1 * sqrt_beta1)));
    const double term1 = 1.0 - 2.0 / (9.0 * a_k);
    const double denom = 1.0 + xk * std::sqrt(2.0 / (a_k - 4.0));
    double z_kurt = kNaN;
    if (denom != 0.0) z_kurt = (term1 - (denom > 0.0 ? 1.0 : -1.0) * std::cbrt((1.0 - 2.0 / a_k) / std::abs(denom))) / std::sqrt(2.0 / (9.0 * a_k));
    out.stat = z_skew * z_skew + z_kurt * z_kurt;
    if (std::isfinite(out.stat)) out.pvalue = tails::chi2_sf(out.stat, 2.0);
  }
  decide_(out, alpha);
  return out;
}

}  // namespace hypothesis
}  // namespace pluss::subsp::stats::inference

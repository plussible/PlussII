#include "pluss/subsp/stats/ts.h"

#include "CodeM/core/Errors.h"
#include "pluss/codem/series_factory.h"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace pluss::subsp::stats::ts {
namespace {

using pluss::Config;
using pluss::Series;

constexpr double kMissing = std::numeric_limits<double>::quiet_NaN();

Series vector_series_(const std::vector<double>& values, const Config& cfg) {
  return pluss::make_series(values, {static_cast<std::int64_t>(values.size())}, cfg);
}

}  // namespace

Decomposition decompose(const Series& x, std::int64_t period, const DecomposeOptions& options, Config cfg) {
  PLUSS_CHECK(x.defined() && x.dim() == 1, "subsp::stats::ts::decompose: expected a defined 1D Series");
  PLUSS_CHECK(period >= 2, "subsp::stats::ts::decompose: the period must be at least 2");
  const auto n = x.numel();
  PLUSS_CHECK(n >= 2 * period, "subsp::stats::ts::decompose: at least two full periods of values are needed");
  const bool multiplicative = options.model == DecomposeModel::Multiplicative;
  const auto observed = x.items<double>();
  for (const double value : observed) {
    PLUSS_CHECK(std::isfinite(value), "subsp::stats::ts::decompose: the values must be finite; fill or drop the missing ones first");
    PLUSS_CHECK(!multiplicative || value > 0.0, "subsp::stats::ts::decompose: the multiplicative model needs positive values");
  }
  const auto m = static_cast<std::size_t>(n), p = static_cast<std::size_t>(period);

  // Trend: a moving average over one period centred on each value; an even period averages two shifted windows (half weights at the ends).
  std::vector<double> trend(m, kMissing);
  const std::size_t half = p / 2;
  for (std::size_t t = half; t + half < m; ++t) {
    double sum = 0.0;
    if (p % 2 == 1) {
      for (std::size_t k = t - half; k <= t + half; ++k) sum += observed[k];
    } else {
      sum = 0.5 * (observed[t - half] + observed[t + half]);
      for (std::size_t k = t - half + 1; k < t + half; ++k) sum += observed[k];
    }
    trend[t] = sum / static_cast<double>(p);
  }

  // Seasonal: the mean of the detrended values at each position of the period, then centred.
  std::vector<double> sum(p, 0.0);
  std::vector<std::size_t> count(p, 0);
  for (std::size_t t = 0; t < m; ++t) {
    if (std::isnan(trend[t])) continue;
    sum[t % p] += multiplicative ? observed[t] / trend[t] : observed[t] - trend[t];
    ++count[t % p];
  }
  std::vector<double> cycle(p);
  double centre = 0.0;
  for (std::size_t k = 0; k < p; ++k) {
    cycle[k] = sum[k] / static_cast<double>(count[k]);
    centre += cycle[k];
  }
  centre /= static_cast<double>(p);
  for (double& value : cycle) value = multiplicative ? value / centre : value - centre;

  std::vector<double> seasonal(m), residual(m, kMissing);
  for (std::size_t t = 0; t < m; ++t) {
    seasonal[t] = cycle[t % p];
    if (!std::isnan(trend[t])) residual[t] = multiplicative ? observed[t] / (trend[t] * seasonal[t]) : observed[t] - trend[t] - seasonal[t];
  }
  Decomposition out;
  out.observed = vector_series_(observed, cfg);
  out.trend = vector_series_(trend, cfg);
  out.seasonal = vector_series_(seasonal, cfg);
  out.residual = vector_series_(residual, cfg);
  out.seasonal_cycle = vector_series_(cycle, cfg);
  return out;
}

}  // namespace pluss::subsp::stats::ts

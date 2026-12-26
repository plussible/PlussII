#include "08_parallel/mc/montecarlo.h"

#include <cmath>

namespace par {

namespace tils = pluss::tils;

double call_price(double spot, double strike, double rate, double vol, double years, std::int64_t paths, std::uint64_t seed) {
  const auto z = pluss::series::randn({paths}, pluss::ScalarType::Float64, seed);
  const auto terminal = (z * (vol * std::sqrt(years)) + ((rate - 0.5 * vol * vol) * years)).exp() * spot;
  const auto payoff = (terminal - strike).clamp_min(0.0);
  return std::exp(-rate * years) * payoff.mean().item<double>();
}

static double normal_cdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

double call_price_exact(double spot, double strike, double rate, double vol, double years) {
  const double d1 = (std::log(spot / strike) + (rate + 0.5 * vol * vol) * years) / (vol * std::sqrt(years));
  const double d2 = d1 - vol * std::sqrt(years);
  return spot * normal_cdf(d1) - strike * std::exp(-rate * years) * normal_cdf(d2);
}

double parallel_call_price(double spot, double strike, double rate, double vol, double years, std::int64_t batches,
                           std::int64_t paths_per_batch, std::uint64_t base_seed) {
  std::vector<double> prices(static_cast<std::size_t>(batches));
  tils::parfor(batches, [&](std::int64_t i, std::uint64_t seed) {
    prices[static_cast<std::size_t>(i)] = call_price(spot, strike, rate, vol, years, paths_per_batch, seed);
  }, {.seed = base_seed});
  double sum = 0.0;
  for (double p : prices) sum += p;
  return sum / static_cast<double>(batches);
}

double slope(const std::vector<double>& x, const std::vector<double>& y) {
  double mx = 0, my = 0;
  for (std::size_t i = 0; i < x.size(); ++i) { mx += x[i]; my += y[i]; }
  mx /= x.size(); my /= y.size();
  double sxy = 0, sxx = 0;
  for (std::size_t i = 0; i < x.size(); ++i) { sxy += (x[i] - mx) * (y[i] - my); sxx += (x[i] - mx) * (x[i] - mx); }
  return sxx > 0 ? sxy / sxx : 0.0;
}

}  // namespace par

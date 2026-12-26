#pragma once

#include <pluss/pluss.h>
#include <pluss/tils.h>

namespace par {

// Price of a European call by Monte Carlo under Black-Scholes, `paths` terminal prices from one seed.
double call_price(double spot, double strike, double rate, double vol, double years, std::int64_t paths, std::uint64_t seed);

// The same price, closed form.
double call_price_exact(double spot, double strike, double rate, double vol, double years);

// Average of `batches` independent Monte Carlo prices, each batch run in parallel with its own seed.
double parallel_call_price(double spot, double strike, double rate, double vol, double years, std::int64_t batches,
                           std::int64_t paths_per_batch, std::uint64_t base_seed);

// Least-squares slope of y on x.
double slope(const std::vector<double>& x, const std::vector<double>& y);

}  // namespace par

#pragma once

// The one rule every variance, standard deviation, standard error and covariance follows when there is a single value.

#include <cstdint>
#include <limits>

#include "pluss/pluss.h"

namespace pluss::table::detail {

// sum_products / (counts - ddof). With one value the sum is exactly 0: the sample form (ddof >= 1) is 0/0, which is NaN,
// and the population form (ddof 0) is 0/1. A NaN or infinite single value stays NaN.
inline pluss::Series spread_ratio(const pluss::Series& sum_products, const pluss::Series& counts, std::int64_t ddof) {
  const auto ratio = sum_products / (counts - static_cast<double>(ddof));
  const auto one = counts.eq(1.0);
  if (ddof > 0) return pluss::series::where(one, std::numeric_limits<double>::quiet_NaN(), ratio);
  return pluss::series::where(one, sum_products * 0.0, ratio);
}

// Where that ratio is an answer rather than a missing value: more values than ddof, or exactly one.
inline pluss::Series spread_defined(const pluss::Series& counts, std::int64_t ddof) {
  return counts.eq(1.0).logical_or(counts.gt(static_cast<double>(ddof)));
}

}  // namespace pluss::table::detail

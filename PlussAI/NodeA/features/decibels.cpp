#include "pluss/ai/audible/features/decibels.h"

#include "../core/waveform.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pluss::ai::audible {

Series to_db(const Series& spectrum, double power, double reference, double floor, std::optional<double> top_db) {
  const ScalarType type = detail::working_type(spectrum, "audible::to_db");
  PLUSS_CHECK(floor > 0.0 && reference > 0.0, "audible::to_db: floor and reference must be positive.");
  const double multiplier = power == 2.0 ? 10.0 : 20.0;
  Series db = spectrum.to(type).clamp_min(floor).log10() * multiplier -
              multiplier * std::log10(std::max(reference, floor));
  if (top_db) {
    PLUSS_CHECK(*top_db >= 0.0, "audible::to_db: top_db must not be negative.");
    PLUSS_CHECK(db.dim() >= 2, "audible::to_db: top_db needs [..., freqs, frames].");
    // one limit for each [channels, freqs, frames] group, so a batch's items do not set each other's
    const std::int64_t channels = db.dim() > 2 ? db.size(-3) : 1;
    const std::vector<std::int64_t> shape(db.sizes().begin(), db.sizes().end());
    const Series groups = db.reshape({-1, channels, db.size(-2), db.size(-1)});
    const Series least = groups.amax(std::vector<std::int64_t>{1, 2, 3}, true) - *top_db;
    db = pluss::series::where(groups.lt(least), least.expand_as(groups), groups).reshape(shape);
  }
  return db.to(result_type(spectrum.scalar_type(), type));
}

}  // namespace pluss::ai::audible

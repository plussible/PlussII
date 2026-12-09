#pragma once

// Energies and magnitudes on a logarithmic scale.

#include <pluss/core.h>

#include <cstdint>
#include <optional>

namespace pluss::ai::audible {

// Decibels. `power` is 2 for energies (10 log10) and 1 for magnitudes (20 log10). Values below `floor` are raised to it
// first. With `top_db`, nothing falls more than that below the loudest value of its [..., channels, freqs, frames] group.
::pluss::Series to_db(const ::pluss::Series& spectrum, double power = 2.0, double reference = 1.0, double floor = 1e-10,
                      std::optional<double> top_db = std::nullopt);

}  // namespace pluss::ai::audible

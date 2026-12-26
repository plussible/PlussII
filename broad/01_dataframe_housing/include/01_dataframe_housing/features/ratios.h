#pragma once

#include <pluss/pluss.h>

namespace housing::features {

// Adds rooms, bedrooms and people per household.
pluss::table::DataFrame add_ratios(const pluss::table::DataFrame& raw);

}  // namespace housing::features

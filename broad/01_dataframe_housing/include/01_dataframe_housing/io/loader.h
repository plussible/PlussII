#pragma once

#include <string>

#include <pluss/pluss.h>

namespace housing::io {

// Reads key=value lines (config/housing.cfg).
std::string setting(const std::string& file, const std::string& key);

// The housing table named by the config, with total_bedrooms' missing values filled by the median.
pluss::table::DataFrame load(const std::string& config_file, bool fill_missing = true);

}  // namespace housing::io

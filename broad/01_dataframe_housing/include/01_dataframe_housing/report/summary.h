#pragma once

#include <string>

#include <pluss/pluss.h>

#include "01_dataframe_housing/features/ratios.h"
#include "01_dataframe_housing/io/loader.h"

namespace housing::report {

// Median house value per ocean_proximity: count, mean, std, max.
pluss::table::DataFrame value_by_proximity(const pluss::table::DataFrame& frame);

// Writes the summary to results/<name>.csv and returns its path.
std::string save(const pluss::table::DataFrame& summary, const std::string& results_dir, const std::string& name);

}  // namespace housing::report

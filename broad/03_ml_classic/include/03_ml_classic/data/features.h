#pragma once

#include <string>
#include <vector>

#include <pluss/ai/lymph.h>
#include <pluss/mic.h>

namespace housing_ml::data {

// The numeric and the text features of the California housing table.
const std::vector<std::string>& numeric_features();
const std::vector<std::string>& category_features();

// Every feature as inputs, median_house_value as the label.
pluss::ai::lymph::workflow::Payload payload(const pluss::table::DataFrame& frame);

}  // namespace housing_ml::data

#pragma once

#include <string>

#include "03_ml_classic/data/features.h"

namespace housing_ml::models {

// A workflow that fills and scales the numbers, one-hot encodes ocean_proximity, then fits `model`.
pluss::ai::lymph::workflow::Workflow make(pluss::ai::lymph::models::Model model);

// Where trained bundles are kept (models/ at the project top) and the save / load pair that uses it.
std::string bundle_path(const std::string& models_dir, const std::string& name);

}  // namespace housing_ml::models

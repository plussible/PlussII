#include "03_ml_classic/models/workflows.h"

#include <filesystem>

namespace housing_ml::models {

namespace lymph = pluss::ai::lymph;

lymph::workflow::Workflow make(lymph::models::Model model) {
  lymph::prep::OneHotEncoderOptions encoder{};
  encoder.max_categories = 16;
  encoder.include_unknown_bucket = true;
  return lymph::workflow::make(
      lymph::workflow::Policy{},
      std::vector<lymph::workflow::WorkflowBranchSpec>{
          lymph::workflow::branch("category", data::category_features(), {{"encode", lymph::prep::stage::one_hot_encoder(encoder)}}),
          lymph::workflow::branch("number", data::numeric_features(), {{"fill", lymph::prep::stage::simple_imputer()},
                                                                       {"scale", lymph::prep::stage::standard_scaler()}}),
      },
      std::move(model));
}

std::string bundle_path(const std::string& models_dir, const std::string& name) {
  std::filesystem::create_directories(models_dir);
  return (std::filesystem::path(models_dir) / (name + ".bundle")).string();
}

}  // namespace housing_ml::models

#include "03_ml_classic/data/features.h"

namespace housing_ml::data {

namespace lymph = pluss::ai::lymph;

const std::vector<std::string>& numeric_features() {
  static const std::vector<std::string> names{"longitude", "latitude", "housing_median_age", "total_rooms", "total_bedrooms",
                                              "population", "households", "median_income"};
  return names;
}

const std::vector<std::string>& category_features() {
  static const std::vector<std::string> names{"ocean_proximity"};
  return names;
}

lymph::workflow::Payload payload(const pluss::table::DataFrame& frame) {
  std::vector<std::string> all = numeric_features();
  all.insert(all.end(), category_features().begin(), category_features().end());
  return lymph::workflow::payload::make(frame).features(all).label("median_house_value").note(lymph::DataNotePolicy::Factorize);
}

}  // namespace housing_ml::data

#include "01_dataframe_housing/features/ratios.h"

namespace housing::features {

using pluss::table::DataFrame;

DataFrame add_ratios(const DataFrame& raw) {
  return raw.assign("rooms_per_household", raw.features("total_rooms") / raw.features("households"))
      .assign("bedrooms_per_room", raw.features("total_bedrooms") / raw.features("total_rooms"))
      .assign("people_per_household", raw.features("population") / raw.features("households"));
}

}  // namespace housing::features

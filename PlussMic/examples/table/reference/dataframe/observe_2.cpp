#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto homes = DataFrame({
      {"home_id",   Shelf(pluss::make_note({"H-104", "H-887", "H-231"}))},
      {"built_on",  Shelf(pluss::make_timeline({"2021-06-14T00:00:00Z",
                                                 "2019-02-03T00:00:00Z",
                                                 "2022-11-30T00:00:00Z"}))},
      {"price",     Shelf(pluss::make_series({412000.0, 268500.0, 559900.0}))},
      {"bedrooms",  Shelf(pluss::make_series(std::vector<std::int64_t>{3, 2, 4}))},
      {"inspected", Shelf(pluss::make_series(std::vector<bool>{true, false, true}))},
  }).title("homes");
  auto with_gap = homes.assign(
      "bedrooms",
      homes.features("bedrooms").put(homes.features("home_id").eq("H-887"),
                                     pluss::null_t{}));

  std::cout << with_gap.observe(-1);   // last row -> H-231
  std::cout << with_gap.observe(1);    // the row whose bedrooms is now null
  return 0;
}

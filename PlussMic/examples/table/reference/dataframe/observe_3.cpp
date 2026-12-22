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
  auto card  = DataFrame(homes.observe(0));
  auto value = card.features("value");   // a Note-kind Shelf, one entry per feature
  std::cout << value; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "east", "west", "east"}))},
       {"city",   Shelf(pluss::make_note({"LA", "Boston", "SF", "NYC"}))},
       {"sales",  Shelf(pluss::make_series({30.0, 10.0, 40.0, 20.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  std::cout << grouped; std::cout << "\n";

  auto flat_sorted = grouped.labels().sort();
  std::cout << flat_sorted; std::cout << "\n";

  auto city_first = grouped.labels().sort(DataFrame::SortLabelOptions{.names = {"city", "region"}});
  std::cout << city_first; std::cout << "\n";
  return 0;
}

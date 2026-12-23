#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto region_by_name = grouped.labels().part("region");
  std::cout << region_by_name; std::cout << "\n";

  auto city_by_position = grouped.labels().part(1);
  std::cout << city_by_position; std::cout << "\n";
  return 0;
}

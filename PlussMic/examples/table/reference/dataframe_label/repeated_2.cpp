#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto by_region = grouped.labels().repeated({"region"});
  std::cout << by_region; std::cout << "\n";

  auto by_full_key = grouped.labels().repeated();
  std::cout << by_full_key; std::cout << "\n";
  return 0;
}

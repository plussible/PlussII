#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "west", "east"}))},
       {"city",   Shelf(pluss::make_note({"NYC", "LA", "SF", "Boston"}))},
       {"sales",  Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto out = grouped.labels().levels();
  std::cout << out; std::cout << "\n";
  return 0;
}

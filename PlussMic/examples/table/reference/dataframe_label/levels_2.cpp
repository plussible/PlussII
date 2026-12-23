#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "west", "east", "east"}))},
       {"city",   Shelf(pluss::make_note({"SF", "LA", "NYC", "Boston"}))},
       {"sales",  Shelf(pluss::make_series({40.0, 30.0, 20.0, 10.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto out = grouped.labels().levels();
  std::cout << out; std::cout << "\n";
  return 0;
}

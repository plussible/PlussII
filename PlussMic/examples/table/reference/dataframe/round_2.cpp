#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({3.14159, 2.71828, 0.0, -1.4142}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  auto two_places = readings.round(2);
  std::cout << two_places; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"a", Shelf(pluss::make_series(std::vector<double>{1.0, 0.0, 3.0, 0.0}), pluss::make_series(std::vector<bool>{true, false, true, false}))},
      {"b", Shelf(pluss::make_series(std::vector<double>{10.0, 11.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false, false}))},
      {"c", Shelf(pluss::make_series(std::vector<double>{100.0, 101.0, 102.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto missing_rows = readings.shownull();
  auto clean_rows = readings.dropnull();
  std::cout << clean_rows << "\n";
  return 0;
}

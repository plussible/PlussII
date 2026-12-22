#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({-1.0, 12.5, -1.0, 30.0}));

  auto nullified = readings.replace(-1.0, pluss::series::null);
  auto filled = nullified.replace(pluss::series::null, 0.0);
  std::cout << nullified; std::cout << "\n";
  std::cout << filled; std::cout << "\n";
  return 0;
}

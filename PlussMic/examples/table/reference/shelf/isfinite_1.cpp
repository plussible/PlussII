#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, std::nan(""), std::numeric_limits<double>::infinity(), 4.0}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << readings.isfinite();
  return 0;
}

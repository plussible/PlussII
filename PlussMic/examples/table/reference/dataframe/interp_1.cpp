#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({
          0.0,
          10.0,
          0.0,
          0.0,
          40.0,
          0.0}), pluss::make_series(std::vector<bool>{false, true, false, false, true, false}))},
  });

  std::cout << readings; std::cout << "\n";
  auto interpolated = readings.interp();
  std::cout << interpolated; std::cout << "\n";
  return 0;
}

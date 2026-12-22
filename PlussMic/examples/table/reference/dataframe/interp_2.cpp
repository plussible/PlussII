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
  auto partially_interpolated = readings.interp({}, 1);
  std::cout << partially_interpolated; std::cout << "\n";
  return 0;
}

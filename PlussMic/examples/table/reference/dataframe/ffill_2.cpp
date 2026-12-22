#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sensor = DataFrame({
      {"sales", Shelf(pluss::make_series({
          0.0,
          0.0,
          10.0,
          0.0,
          0.0,
          0.0,
          20.0}), pluss::make_series(std::vector<bool>{false, false, true, false, false, false, true}))},
  });
  auto partially_filled = sensor.ffill(2);
  std::cout << partially_filled; std::cout << "\n";
  return 0;
}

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

  std::cout << sensor; std::cout << "\n";
  auto filled = sensor.ffill();
  std::cout << filled; std::cout << "\n";
  return 0;
}

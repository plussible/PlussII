#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"reading", Shelf(pluss::make_series({3.14159, 2.71828, 0.0, -1.4142}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });

  std::cout << readings; std::cout << "\n";
  auto whole = readings.round();
  std::cout << whole; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false})));
  std::cout << readings; std::cout << "\n";

  std::cout << readings.labels().monotonic();
  std::cout << readings.labels().monotonic(true, false, false);
  return 0;
}

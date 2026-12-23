#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({3.0, 2.0, 1.0}))}},
      Shelf(pluss::make_series({30.0, 0.0, 10.0}), pluss::make_series(std::vector<bool>{true, false, true})));

  auto out = readings.labels().notnull();
  std::cout << out; std::cout << "\n";
  return 0;
}

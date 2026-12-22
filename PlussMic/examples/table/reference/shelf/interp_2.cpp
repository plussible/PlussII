#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({
      10.0,
      0.0,
      0.0,
      40.0,
      50.0}), pluss::make_series(std::vector<bool>{true, false, false, true, true}));
  auto out2 = readings.interp(1);
  std::cout << out2; std::cout << "\n";
  return 0;
}

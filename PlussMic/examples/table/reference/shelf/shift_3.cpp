#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out3 = readings.shift(0);
  std::cout << out3; std::cout << "\n";
  return 0;
}

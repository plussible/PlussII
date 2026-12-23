#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));
  std::cout << readings; std::cout << "\n";

  auto out = readings.labels().pos(10.0);
  std::cout << out; std::cout << "\n";
  return 0;
}

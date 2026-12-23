#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                       .label().set(Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));

  auto out2 = readings.label().pos(10.0);
  std::cout << out2; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out3 = readings.weigh({1.0, 2.0, 3.0}, WindowStatistic::Sum);
  std::cout << out3; std::cout << "\n";
  return 0;
}

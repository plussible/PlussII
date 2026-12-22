#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = readings.weigh({1.0, 2.0, 3.0}, WindowStatistic::Mean, 3);
  std::cout << out2; std::cout << "\n";
  return 0;
}

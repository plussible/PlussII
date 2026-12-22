#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out = readings.scan(ScanStatistic::Sum);
  std::cout << out; std::cout << "\n";
  return 0;
}

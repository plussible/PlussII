#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto expanding_mean = readings.features({"load"}).ts().expanding();
  std::cout << expanding_mean; std::cout << "\n";
  auto expanding_std = readings.features({"load"}).ts().expanding(WindowStatistic::Std);
  std::cout << expanding_std; std::cout << "\n";
  return 0;
}

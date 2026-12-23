#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  auto min_a = readings.features({"load"}).ts().weigh({0.25, 0.75}, WindowStatistic::Minimum);
  std::cout << min_a; std::cout << "\n";

  auto min_b = readings.features({"load"}).ts().weigh({5.0, 100.0}, WindowStatistic::Minimum);
  std::cout << min_b; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  auto centered = readings.features({"load"}).ts().rolling(
      3, WindowStatistic::Mean, WindowOptions{.centered = true});
  std::cout << centered; std::cout << "\n";
  return 0;
}

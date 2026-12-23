#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings_with_null = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series(
          {10.0, 0.0, 15.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true, true}))},
  });

  auto keep_gap = readings_with_null.features({"load"}).ts().ewm(0.5);
  std::cout << keep_gap; std::cout << "\n";

  auto skip_gap = readings_with_null.features({"load"}).ts().ewm(
      0.5, WindowStatistic::Mean, true, true, 1, true);
  std::cout << skip_gap; std::cout << "\n";
  return 0;
}

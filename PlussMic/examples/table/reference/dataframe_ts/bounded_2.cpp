#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  auto exclude_current = [](std::int64_t size, const WindowOptions&) {
    std::vector<std::int64_t> starts(size, 0);
    std::vector<std::int64_t> ends(size);
    for (std::int64_t row = 0; row < size; ++row) {
      ends[row] = row;  // stop before the current row
    }
    return std::make_pair(starts, ends);
  };
  auto summed = readings.features({"load"}).ts().bounded(exclude_current, WindowStatistic::Sum);
  std::cout << summed; std::cout << "\n";
  return 0;
}

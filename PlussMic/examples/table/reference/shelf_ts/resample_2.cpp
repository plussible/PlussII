#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto axis = Shelf(pluss::make_timeline({
      "2024-01-01T08:00:00Z", "2024-01-01T20:00:00Z",
      "2024-01-03T10:00:00Z", "2024-01-03T15:00:00Z"}));
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 5.0}));
  auto mean = readings.ts().resample(axis, "D", pluss::subsp::stats::ts::ResampleOp::Mean);
  std::cout << mean.values;
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({4, 3, 2, 1}))},
      {"load",      Shelf(pluss::make_series({30.0, 15.0, 20.0, 10.0}))},
  });

  DataFrame::WindowSpec spec;
  spec.feature = "load";
  spec.op = ShelfWindowOp::RollingMean;
  spec.window = 2;

  auto out = readings.features({"load"}).ts().window({spec});
  std::cout << out; std::cout << "\n";
  return 0;
}

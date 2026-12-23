#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  DataFrame::WindowSpec spec;
  spec.feature = "load";
  spec.op = ShelfWindowOp::RollingMean;
  spec.window = 2;

  auto out = readings.features({"load"}).ts().window({spec});
  std::cout << out; std::cout << "\n";
  return 0;
}

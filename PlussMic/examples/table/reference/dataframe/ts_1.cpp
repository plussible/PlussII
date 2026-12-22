#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"load",      Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  std::cout << readings; std::cout << "\n";
  auto lagged = readings.features({"load"}).ts().lag(1);
  std::cout << lagged; std::cout << "\n";
  return 0;
}

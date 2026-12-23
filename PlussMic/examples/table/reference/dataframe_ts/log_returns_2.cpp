#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto signed_readings = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3}))},
      {"delta",     Shelf(pluss::make_series({10.0, -5.0, 20.0}))},
  });

  auto pct = signed_readings.features({"delta"}).ts().returns(1);
  std::cout << pct; std::cout << "\n";

  auto log_pct = signed_readings.features({"delta"}).ts().log_returns(1);
  std::cout << log_pct; std::cout << "\n";
  return 0;
}

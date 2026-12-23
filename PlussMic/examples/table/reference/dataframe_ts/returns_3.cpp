#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto zero_base = DataFrame({
      {"sensor_id", Shelf(pluss::make_series({1, 2, 3}))},
      {"delta",     Shelf(pluss::make_series({10.0, 0.0, 20.0}))},
  });

  auto out2 = zero_base.features({"delta"}).ts().returns(1);
  std::cout << out2; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = values.ts().rolling_block(
      {3},
      TsRollingBlockOptions{
          .include_mean = false, .include_std = false,
          .include_min = true, .include_max = true,
          .include_sum = true, .include_var = true});
  std::cout << out2; std::cout << "\n";
  return 0;
}

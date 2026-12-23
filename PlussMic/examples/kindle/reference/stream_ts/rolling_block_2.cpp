#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}));
  pluss::table::TsRollingBlockOptions options;
  options.include_min = true;
  options.include_max = true;
  options.include_sum = true;
  options.include_var = true;
  std::cout << data.ts().rolling_block({3}, options) << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))});
  pluss::table::TsRollingBlockOptions options;
  options.include_mean = false;
  options.include_std = false;
  options.include_min = true;
  options.include_max = true;
  options.include_sum = true;
  options.include_var = true;
  std::cout << ct.ts().rolling_block({3}, options).to_string() << "\n";
  return 0;
}

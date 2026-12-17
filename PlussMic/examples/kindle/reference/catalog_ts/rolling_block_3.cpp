#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))});
  pluss::table::TsRollingBlockOptions options;
  options.include_std = false;
  options.min_periods = 3;
  std::cout << ct.ts().rolling_block({3}, options).to_string() << "\n";
  return 0;
}

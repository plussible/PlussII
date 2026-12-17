#include <pluss/pluss.h>

#include <iostream>

using namespace pluss::kindle::literals;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto ct = Catalog({"load"_k = Stream(pluss::make_series({10.0, 20.0, 30.0})),
                           "price"_k = Stream(pluss::make_series({5.0, 7.0, 6.0}))});
  pluss::table::TsRollingBlockOptions options;
  options.include_std = false;
  std::cout << ct.ts().rolling_block({2}, options).to_string() << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  const std::vector<pluss::table::DataFrame::WindowSpec> specs = {{"load_max", "load", pluss::table::ShelfWindowOp::RollingMax, 3, 1}};
  std::cout << data.ts().rolling(specs, false) << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"load", Stream(pluss::make_series({10.0, 20.0, 15.0, 30.0}))}, {"cost", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))}});
  std::cout << data.ts().rolling(3, pluss::table::WindowStatistic::Sum, pluss::table::WindowOptions{.min_count = 3}) << "\n";
  return 0;
}

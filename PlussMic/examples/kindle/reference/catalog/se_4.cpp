#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << data.se(pluss::kindle::Axis::Entry, pluss::table::ErrorTarget::Mean, options) << "\n";
  return 0;
}

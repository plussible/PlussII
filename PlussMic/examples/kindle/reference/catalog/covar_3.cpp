#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Stream(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  pluss::table::StatisticOptions options;
  options.min_count = 6;
  std::cout << data.covar(options) << "\n";
  return 0;
}

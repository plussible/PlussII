#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 10.0}))},
      {"b", Stream(pluss::make_series({2.0, 2.0, 5.0, 1.0}))},
      {"c", Stream(pluss::make_series({9.0, 1.0, 1.0, 4.0}))},
      {"d", Stream(pluss::make_series({3.0, 3.0, 8.0, 2.0}))},
      {"e", Stream(pluss::make_series({1.0, 1.0, 2.0, 9.0}))},
  });
  std::cout << data.kurtosis(pluss::kindle::Axis::Key) << "\n";
  return 0;
}

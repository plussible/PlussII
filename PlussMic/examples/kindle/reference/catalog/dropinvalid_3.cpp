#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 4.0}))},
      {"b", Stream(pluss::make_series({5.0, std::numeric_limits<double>::quiet_NaN(), 7.0, 8.0}))},
  });
  std::cout << data.dropinvalid({}, true) << "\n";
  return 0;
}

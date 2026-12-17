#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto x = Stream(pluss::make_series({1.0, 2.0, nan, 4.0, 5.0}), pluss::make_series({true, true, true, false, true}));
  const auto y = Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "corr: " << x.corr(y) << "\n";
  return 0;
}

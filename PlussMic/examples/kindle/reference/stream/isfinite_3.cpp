#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  const auto usable = data.isfinite();
  std::cout << usable.land(data.gt(0.0)).to_string() << "\n";
  return 0;
}

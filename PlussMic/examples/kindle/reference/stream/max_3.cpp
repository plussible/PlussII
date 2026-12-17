#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto flags = Stream(pluss::make_series({true, false, true}));
  const auto data = Stream(pluss::make_series({3.0, nan, 4.0}));
  std::cout << "flags: " << flags.max().to_int() << "\n";
  std::cout << "with NaN: " << data.max().to_dbl() << "\n";
  return 0;
}

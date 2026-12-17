#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Stream(pluss::make_series({3.0, nan, 4.0}));
  std::cout << "mean: " << data.mean().to_dbl() << "\n";
  std::cout << "without NaN: " << data.dropnan().mean().to_dbl() << "\n";
  return 0;
}

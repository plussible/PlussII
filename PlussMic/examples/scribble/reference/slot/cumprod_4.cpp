#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto data = Slot(pluss::make_series({3.0, nan, 4.0}));
  std::cout << data.cumprod();
  return 0;
}

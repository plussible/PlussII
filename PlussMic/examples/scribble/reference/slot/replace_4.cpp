#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, 3.0, nan}));
  std::cout << data.replace(nan, 0.0).tabelize().to_string() << "\n";
  std::cout << data.replace(nan, pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 2.0}),
      pluss::make_series({true, true, true, false}));
  std::cout << data.dropinvalid() << "\n";
  return 0;
}

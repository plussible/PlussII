#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 2.0}),
      pluss::make_series({true, true, true, false}));
  std::cout << data.dropinvalid().to_string() << "\n";
  return 0;
}

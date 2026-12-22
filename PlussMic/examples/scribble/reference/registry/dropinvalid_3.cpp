#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 4.0}))},
      {"b", Slot(pluss::make_series({5.0, std::numeric_limits<double>::quiet_NaN(), 7.0, 8.0}))},
  });
  std::cout << data.dropinvalid({}, true) << "\n";
  return 0;
}

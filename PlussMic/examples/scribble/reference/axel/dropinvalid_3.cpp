#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  std::cout << data.dropinvalid().depth() << "\n";
  return 0;
}

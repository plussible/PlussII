#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  std::cout << data.dropinvalid().depth() << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  try {
    std::cout << data.dropinvalid({"price"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}

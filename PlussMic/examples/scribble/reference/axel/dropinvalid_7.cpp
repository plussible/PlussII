#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  try {
    std::cout << data.dropinvalid({"price"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}

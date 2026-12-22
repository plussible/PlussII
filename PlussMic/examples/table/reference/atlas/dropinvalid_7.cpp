#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  try {
    std::cout << data.dropinvalid({"price"}).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}

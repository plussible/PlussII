#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}}),
  });
  try {
    std::cout << data.ts().resample("D").first().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}

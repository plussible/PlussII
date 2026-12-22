#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, std::numeric_limits<double>::infinity(), 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::infinity()}))}}),
  });
  try {
    std::cout << data.dropposinf({"price"}).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropposinf: " << e.message() << "\n";
  }
  return 0;
}

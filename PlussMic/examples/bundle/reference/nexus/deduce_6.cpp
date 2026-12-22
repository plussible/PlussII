#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"a", DataFrame({{"x", Shelf(pluss::make_series({1.0, 2.0}))}})},
      {"b", DataFrame({{"y", Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  std::cout << data.deduce().ncases() << "\n";
  return 0;
}

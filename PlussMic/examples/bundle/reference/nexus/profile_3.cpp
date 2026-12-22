#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, false}))}})},
  });
  std::cout << data.profile().features({"table", "null_cells", "null_frac"}) << "\n";
  return 0;
}

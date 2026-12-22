#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, false}))}})},
  });
  std::cout << data.profile().features({"table", "null_cells", "null_frac"}) << "\n";
  return 0;
}

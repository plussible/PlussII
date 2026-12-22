#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto source = pluss::bundle::Nexus({
      {"orders", pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  const auto data = Locus::from_nexus(source);
  std::cout << data.ntables() << "\n";
  std::cout << data.catalog("orders").maxentries() << "\n";
  return 0;
}

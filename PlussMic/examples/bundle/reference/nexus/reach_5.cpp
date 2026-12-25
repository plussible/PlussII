#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  // Two tables that exist, with no relationship declared between them: nothing links the rows of one to the other.
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}})},
      {"warehouses", DataFrame({{"warehouse_id", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  try {
    data.reach("customers", "warehouses", pluss::make_series({1.0, 0.0}));
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}

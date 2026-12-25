#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  try {
    const auto data = Nexus({
        {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}})},
        {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 2.0}))}})},
    });
    const auto keep = pluss::make_series({1.0, 0.0});   // two entries for a table of three rows
    data.reach("orders", "customers", keep);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  const auto declared = data.meta({{"customers", customers_meta}, {"orders", orders_meta}});
  std::cout << std::boolalpha << (declared.has_meta("customers")) << "\n";
  std::cout << std::boolalpha << (declared.has_meta("orders")) << "\n";
  return 0;
}

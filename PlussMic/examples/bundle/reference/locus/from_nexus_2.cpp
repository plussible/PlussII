#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto source = pluss::bundle::Nexus({
      {"customers", pluss::table::DataFrame({{"customer_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}})},
      {"orders", pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({10.0, 11.0}))}, {"customer_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  pluss::bundle::nexus::Relationship rel;
  rel.name = "orders_customers";
  rel.left_table = "orders";
  rel.right_table = "customers";
  rel.keys = {{"customer_id", "customer_id"}};
  const auto data = Locus::from_nexus(source.add_relationship(rel));
  std::cout << data.nrelationships() << "\n";
  std::cout << std::boolalpha << (data.has_relationship("orders_customers")) << "\n";
  return 0;
}

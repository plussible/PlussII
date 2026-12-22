#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben"}))}, {"signup_at", Shelf(pluss::make_timeline({"2024-01-08T00:00:00Z", "2024-01-01T00:00:00Z"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({101.0, 102.0, 103.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0}))}, {"amount", Shelf(pluss::make_series({50.0, 30.0, 75.0}))}, {"ordered_at", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-11T00:00:00Z", "2024-01-01T00:00:00Z"}))}})},
  });
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  customers_meta.time_field = "signup_at";
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.time_field = "ordered_at";
  pluss::bundle::nexus::Relationship rel;
  rel.name = "orders_customers";
  rel.left_table = "orders";
  rel.right_table = "customers";
  rel.keys = {{"customer_id", "customer_id"}};
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}}).add_relationship(rel);
  using namespace pluss::bundle::nexus;
  std::cout << data.pull("customers", {take("name"), sum("orders.amount").root_windowed(7, "d").named("early")}) << "\n";
  return 0;
}

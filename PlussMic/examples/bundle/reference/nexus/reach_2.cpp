#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 3.0}))}})},
  });
  pluss::bundle::nexus::TableMeta cities_meta;
  cities_meta.primary_key = {"city"};
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.primary_key = {"order_id"};
  pluss::bundle::nexus::Relationship orders_customers;
  orders_customers.name = "orders_customers";
  orders_customers.left_table = "orders";
  orders_customers.right_table = "customers";
  orders_customers.keys = {{"customer_id", "customer_id"}};
  orders_customers.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  pluss::bundle::nexus::Relationship customers_cities;
  customers_cities.name = "customers_cities";
  customers_cities.left_table = "customers";
  customers_cities.right_table = "cities";
  customers_cities.keys = {{"city", "city"}};
  customers_cities.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  const auto data = base.meta({{"cities", cities_meta}, {"customers", customers_meta}, {"orders", orders_meta}}).add_relationships({orders_customers, customers_cities});
  // Keep the Ashanti city only. The orders reach it through the customers, two links away.
  const auto keep = pluss::make_series({0.0, 0.0, 1.0});
  const auto orders = data.frame("orders");
  const auto customers = data.frame("customers");
  std::cout << DataFrame({{"order_id", orders.features("order_id")}, {"reached", Shelf(data.reach("orders", "cities", keep).to(pluss::ScalarType::Float64))}}).to_string() << "\n";
  std::cout << DataFrame({{"customer_id", customers.features("customer_id")}, {"reached", Shelf(data.reach("customers", "cities", keep).to(pluss::ScalarType::Float64))}}).to_string() << "\n";
  return 0;
}

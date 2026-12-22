#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto base = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({101.0, 102.0, 103.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0}))}, {"amount", Stream(pluss::make_series({50.0, 30.0, 75.0}))}, {"ordered_at", Stream(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-11T00:00:00Z", "2024-01-01T00:00:00Z"}))}})},
  });
  locus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  locus::TableMeta orders_meta;
  orders_meta.time_field = "ordered_at";
  locus::Relationship rel;
  rel.name = "orders_customers";
  rel.left_table = "orders";
  rel.right_table = "customers";
  rel.keys = {{"customer_id", "customer_id"}};
  const auto data = base.meta("customers", customers_meta).meta("orders", orders_meta).add_relationship(rel);
  using namespace pluss::bundle::locus;
  std::cout << data.pull("customers").add({take("name"), sum("orders.amount").windowed(7, "d").named("recent")}).collect() << "\n";
  return 0;
}

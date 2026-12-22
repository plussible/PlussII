#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto linked = data.link("customers", "customer_id", "orders", "customer_id", locus::RelationshipCardinality::OneToMany);
  for (const auto& rel : linked.relationships()) std::cout << rel.name << ": " << rel.left_table << " -> " << rel.right_table << "\n";
  std::cout << (linked.relationships().front().cardinality == locus::RelationshipCardinality::OneToMany) << "\n";
  return 0;
}

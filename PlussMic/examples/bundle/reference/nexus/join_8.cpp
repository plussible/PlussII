#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"vips", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Cy"}))}, {"level", Shelf(pluss::make_note({"gold", "silver"}))}})},
  });
  pluss::bundle::nexus::JoinSpec spec;
  spec.keys = {{"customer_id", "customer_id"}};
  spec.right_suffix = "_vip";
  std::cout << data.join("customers", "vips", spec).features({"customer_id", "name", "name_vip", "level"}) << "\n";
  return 0;
}

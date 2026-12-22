#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  }, Shelf(pluss::make_note({"mon", "tue"})));
  {
    const auto kept = data.inject(atlas);
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}

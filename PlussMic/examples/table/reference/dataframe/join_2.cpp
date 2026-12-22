#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units",    Shelf(pluss::make_series({2, 1, 4}))},
  });

  auto region_lookup = DataFrame({
      {"city",       Shelf(pluss::make_note({"Accra Region", "Tema Region", "Kumasi Region"}))},
      {"ship_days",  Shelf(pluss::make_series({2, 3, 5}))},
  });

  auto out = orders.join(region_lookup);  // collision_suffix defaults to "_right"
  std::cout << out; std::cout << "\n";
  return 0;
}

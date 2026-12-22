#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto totals = orders.group()
                    .by({"city"})
                    .agg({
                        {"units_total", "units", DataFrame::GroupOp::Sum},
                    });
  auto keep = totals.features("units_total").gt(4.0);
  auto only_large = orders.group().by({"city"}).filter(keep);
  std::cout << only_large; std::cout << "\n";
  return 0;
}

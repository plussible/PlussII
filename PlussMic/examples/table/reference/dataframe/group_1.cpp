#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });

  auto by_city = orders.group({.dropnull = true})
                     .by({"city"})
                     .agg({
                         {"units_total", "units", DataFrame::GroupOp::Sum},
                         {"avg_price", "price", DataFrame::GroupOp::Mean},
                     });
  std::cout << by_city; std::cout << "\n";
  return 0;
}

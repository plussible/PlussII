#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto city_mean = orders.group()
                      .by({"city"})
                      .transform({
                          {"price_mean", "price", DataFrame::GroupOp::Mean},
                      });
  std::cout << city_mean; std::cout << "\n";
  return 0;
}

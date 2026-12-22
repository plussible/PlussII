#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 1, 3}))},
      {"price",  Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0}))},
  });
  auto means = orders.features({"city", "units", "price"})
                   .group()
                   .by({"city"})
                   .mean();
  std::cout << means; std::cout << "\n";
  return 0;
}

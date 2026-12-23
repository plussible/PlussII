#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({90.0, 120.0, 100.0}))},
       {"sales_price", Shelf(pluss::make_series({1.8, 2.0, 1.5}))},
       {"city",        Shelf(pluss::make_note({"Kumasi", "Tema", "Accra"}))}});
  std::cout << orders; std::cout << "\n";

  auto out = orders.feataxis().prefix("raw_");
  std::cout << out; std::cout << "\n";
  return 0;
}

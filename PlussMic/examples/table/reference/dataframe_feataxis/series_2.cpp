#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"in_stock",     Shelf(pluss::make_series({true, false, true}))}});

  auto out = orders.feataxis().series();
  std::cout << out; std::cout << "\n";
  return 0;
}

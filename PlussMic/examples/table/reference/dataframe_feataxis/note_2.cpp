#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))}});

  auto out = readings.feataxis().note();
  std::cout << out; std::cout << "\n";
  return 0;
}

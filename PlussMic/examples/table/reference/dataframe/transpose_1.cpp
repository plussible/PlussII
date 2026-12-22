#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders_small = DataFrame({
      {"units",      Shelf(pluss::make_series({2, 5, 1}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 0.0}), pluss::make_series(std::vector<bool>{true, true, false}))},
  });

  auto flipped = orders_small.transpose();
  std::cout << flipped; std::cout << "\n";
  std::cout << flipped.dtypes();
  return 0;
}

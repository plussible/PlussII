#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders_wide = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.08}))},
  });

  auto half_the_features = orders_wide.sample(0.5, false, Axis::Feature);
  std::cout << half_the_features; std::cout << "\n";
  return 0;
}

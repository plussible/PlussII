#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders_with_price = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 42.0, 1150.0, 320.0}))},
  });

  // Suppose 42.0 was actually a placeholder for "price not yet set" upstream.
  auto out = orders_with_price.replace(42.0, pluss::series::null);
  std::cout << out; std::cout << "\n";
  return 0;
}

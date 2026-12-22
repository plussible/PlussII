#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders_with_price = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 42.0, 1150.0, 320.0}))},
  });
  auto out2 = orders_with_price.replace(42.0, pluss::series::null).replace(pluss::series::null, 0.0, {"unit_price"});
  std::cout << out2; std::cout << "\n";
  return 0;
}

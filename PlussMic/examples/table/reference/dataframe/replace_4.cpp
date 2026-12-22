#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 42.0, 1150.0, 320.0}))},
  });
  auto renumbered = ids.replace(
      pluss::make_series({101}),
      pluss::make_series({9101}),
      {"order_id"});
  std::cout << renumbered; std::cout << "\n";
  return 0;
}

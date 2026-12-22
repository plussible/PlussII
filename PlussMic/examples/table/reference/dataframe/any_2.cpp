#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto checks = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"in_stock", Shelf(pluss::make_series({true, true, false, true, false, true}, pluss::ScalarType::Bool))},
      {"paid",     Shelf(pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool))},
  });
  auto needs_attention = checks.features({"in_stock", "paid"}).any(Axis::Feature);
  std::cout << needs_attention; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto status_valid = pluss::make_series({true, true, true, true, false, true}, pluss::ScalarType::Bool);
  auto orders_status = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
      {"status",     Shelf(pluss::make_note({"shipped", "shipped", "shipped", "shipped", "", "shipped"}), status_valid)},
  });

  auto counts_all = orders_status.count();
  std::cout << counts_all; std::cout << "\n";
  return 0;
}

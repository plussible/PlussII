#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto price_observed = bad.notnull({"unit_price"});
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}

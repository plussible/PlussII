#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders_small = DataFrame({
      {"units",      Shelf(pluss::make_series({2, 5, 1}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 0.0}), pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  DataFrame bad;
  try {
    auto flipped = bad.transpose();
  } catch (const pluss::Error& e) {
    std::cout << "transpose: " << e.message() << "\n";
  }
  return 0;
}

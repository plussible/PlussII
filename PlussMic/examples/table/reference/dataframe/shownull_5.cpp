#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"customer_id", pluss::make_series(std::vector<std::int64_t>{1, 2, 3})},
      {"age",         Shelf(pluss::make_series(std::vector<double>{34.0, 0.0, 29.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
      {"income",      Shelf(pluss::make_series(std::vector<double>{0.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{false, false, false}))},
      {"score",       pluss::make_series(std::vector<double>{710.0, 688.0, 701.0})},
  });

  auto null_features = wide.shownull(Axis::Feature);
  std::cout << null_features; std::cout << "\n";
  return 0;
}

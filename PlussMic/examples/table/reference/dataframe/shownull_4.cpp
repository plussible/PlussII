#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sparse = DataFrame({
      {"x", Shelf(pluss::make_series(std::vector<double>{0.0, 1.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{false, true, false, false}))},
      {"y", Shelf(pluss::make_series(std::vector<double>{0.0, 2.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{false, true, false, true}))},
  });

  auto fully_null_rows = sparse.shownull(Axis::Case, true);
  std::cout << fully_null_rows; std::cout << "\n";
  return 0;
}

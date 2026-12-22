#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sparse = DataFrame({
      {"x", Shelf(pluss::make_series(std::vector<double>{0.0, 1.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{false, true, false, false}))},
      {"y", Shelf(pluss::make_series(std::vector<double>{0.0, 2.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{false, true, false, true}))},
  });
  DataFrame bad;
  try {
    auto fully_null_rows = bad.shownull(Axis::Case, true);
  } catch (const pluss::Error& e) {
    std::cout << "shownull: " << e.message() << "\n";
  }
  return 0;
}

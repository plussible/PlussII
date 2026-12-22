#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions2 = DataFrame({
      {"sales", Shelf(pluss::make_series({100.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));

  auto peak_skip = regions2.csmax(Axis::Case, true);
  std::cout << peak_skip; std::cout << "\n";

  auto peak_no_skip = regions2.csmax(Axis::Case, false);
  std::cout << peak_no_skip; std::cout << "\n";
  return 0;
}

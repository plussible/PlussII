#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions2 = DataFrame({
      {"sales", Shelf(pluss::make_series({100.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));

  auto trough_skip = regions2.csmin(Axis::Case, true);
  std::cout << trough_skip; std::cout << "\n";

  auto trough_no_skip = regions2.csmin(Axis::Case, false);
  std::cout << trough_no_skip; std::cout << "\n";
  return 0;
}

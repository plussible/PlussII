#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"age", Shelf(pluss::make_series({30.0, 0.0, 28.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto right = DataFrame({
      {"age", Shelf(pluss::make_series({26.0, 40.0, 22.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  std::cout << left.update(right, false) << "\n";
  std::cout << left.update(right, true) << "\n";
  return 0;
}

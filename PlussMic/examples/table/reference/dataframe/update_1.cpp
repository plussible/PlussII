#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame({
      {"name", Shelf(pluss::make_note({"Ama", "Kofi", "Efua"}))},
      {"age",  Shelf(pluss::make_series({30.0, std::nullopt, 28.0}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  std::cout << left; std::cout << "\n";

  auto right = DataFrame({
      {"age",   Shelf(pluss::make_series({26.0, 40.0, 22.0}))},
      {"score", Shelf(pluss::make_series({88.0, 91.0, 75.0}))},
  }, Shelf(pluss::make_note({"c2", "c3", "c4"})));
  std::cout << right; std::cout << "\n";
  auto updated = left.update(right);
  std::cout << updated; std::cout << "\n";
  return 0;
}

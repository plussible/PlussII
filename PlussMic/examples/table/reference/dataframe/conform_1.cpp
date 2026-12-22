#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"b", Shelf(pluss::make_series({1, 2, 3}))},
      {"a", Shelf(pluss::make_series({10, 20, 30}))},
      {"c", Shelf(pluss::make_note({"p", "q", "r"}))},
  }, Shelf(pluss::make_note({"x", "y", "z"})));
  std::cout << raw; std::cout << "\n";
  auto reference = DataFrame({
      {"a", Shelf(pluss::make_series({0, 0, 0}))},
      {"b", Shelf(pluss::make_series({0, 0, 0}))},
      {"c", Shelf(pluss::make_note({"", "", ""}))},
  }, Shelf(pluss::make_note({"z", "x", "y"})));

  auto conformed = raw.conform(reference);
  std::cout << conformed; std::cout << "\n";
  return 0;
}

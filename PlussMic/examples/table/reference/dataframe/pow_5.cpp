#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto exponents_by_label = DataFrame({
      {"col1", Shelf(pluss::make_series({3.0, 1.0, 2.0}))},
      {"col2", Shelf(pluss::make_series({1.0, 2.0, 1.0}))},
  }, Shelf(pluss::make_note({"c", "a", "b"})));
  std::cout << exponents_by_label; std::cout << "\n";

  auto out = values.pow(exponents_by_label, AlignOptions{.align = AlignBy::Caselbl});
  std::cout << out; std::cout << "\n";
  return 0;
}

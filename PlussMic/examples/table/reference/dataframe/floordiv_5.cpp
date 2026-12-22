#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto divisors_by_label = DataFrame({
      {"col1", Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"col2", Shelf(pluss::make_series({4.0, 5.0, 3.0}))},
  }, Shelf(pluss::make_note({"c", "a", "b"})));
  std::cout << divisors_by_label; std::cout << "\n";

  auto out = counts.floordiv(divisors_by_label, AlignOptions{.align = AlignBy::Caselbl});
  std::cout << out; std::cout << "\n";
  return 0;
}

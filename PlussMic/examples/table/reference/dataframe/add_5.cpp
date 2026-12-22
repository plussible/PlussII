#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto bumps = DataFrame({
      {"col1", Shelf(pluss::make_series({300.0, 100.0, 200.0}))},
      {"col2", Shelf(pluss::make_series({3000.0, 1000.0, 2000.0}))},
  }, Shelf(pluss::make_note({"c", "a", "b"})));
  auto out_by_label = prices.add(bumps, AlignOptions{.align = pluss::table::AlignBy::Caselbl});
  std::cout << out_by_label; std::cout << "\n";
  return 0;
}

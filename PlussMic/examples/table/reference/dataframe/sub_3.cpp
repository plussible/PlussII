#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_case_discount = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out = prices.sub(per_case_discount, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}

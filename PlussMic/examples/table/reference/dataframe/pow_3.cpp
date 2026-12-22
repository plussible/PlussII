#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"base",  pluss::make_series({2.0, 3.0, 4.0})},
      {"scale", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_case_exp = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out = values.pow(per_case_exp, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}

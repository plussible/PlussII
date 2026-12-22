#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_case_divisor = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = counts.floordiv(per_case_divisor, Axis::Case);
  std::cout << out; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
      {"extra", pluss::make_series({15.0, 22.0, 13.0})},
  }, pluss::make_note({"a", "b", "c"}));

  std::cout << counts; std::cout << "\n";
  auto out = counts.floordiv(2.0);
  std::cout << out; std::cout << "\n";
  return 0;
}

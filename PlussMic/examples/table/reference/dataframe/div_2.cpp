#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto out_truediv = counts.truediv(2.0);
  std::cout << out_truediv; std::cout << "\n";
  return 0;
}

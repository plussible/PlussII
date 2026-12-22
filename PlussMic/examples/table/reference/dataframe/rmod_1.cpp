#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto reflected = values.rmod(10.0);
  std::cout << reflected; std::cout << "\n";
  auto forward = values.mod(10.0);
  std::cout << forward; std::cout << "\n";
  return 0;
}

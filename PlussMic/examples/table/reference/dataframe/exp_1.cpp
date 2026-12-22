#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({0.0, 1.0, 2.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.exp();
  std::cout << out; std::cout << "\n";
  return 0;
}

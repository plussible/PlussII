#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({1.0, 2.718281828459045, 7.38905609893065})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.log();
  std::cout << out; std::cout << "\n";
  return 0;
}

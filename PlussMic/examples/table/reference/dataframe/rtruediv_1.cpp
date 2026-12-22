#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.rtruediv(10.0);
  std::cout << out; std::cout << "\n";
  auto out_rdiv = values.rdiv(10.0);
  std::cout << out_rdiv; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, false}, pluss::ScalarType::Bool));
  auto right = Shelf(pluss::make_series({false, false, true}, pluss::ScalarType::Bool));

  auto out = left.ror(right);
  std::cout << out; std::cout << "\n";
  return 0;
}

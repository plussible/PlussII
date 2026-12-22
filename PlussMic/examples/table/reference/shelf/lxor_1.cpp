#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool));
  auto right = Shelf(pluss::make_series({true, true, false}, pluss::ScalarType::Bool));

  auto out = left.lxor(right);
  std::cout << out; std::cout << "\n";
  return 0;
}

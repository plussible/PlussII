#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto divisors = Shelf(pluss::make_series({4.0, 7.0, 9.0}));
  auto out_pair = amounts.floordiv(divisors);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}

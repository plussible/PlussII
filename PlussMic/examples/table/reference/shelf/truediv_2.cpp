#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto splits = Shelf(pluss::make_series({4.0, 8.0, 9.0}));
  auto out_pair = prices.truediv(splits);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}

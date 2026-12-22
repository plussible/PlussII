#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.rtruediv(4.0);
  std::cout << out; std::cout << "\n";
  return 0;
}

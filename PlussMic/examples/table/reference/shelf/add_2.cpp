#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto boost = Shelf(pluss::make_series({2.0, 4.0, 5.0}));
  auto out_pair = prices.add(boost);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}

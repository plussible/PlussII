#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto exps = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out_pair = base.rpow(exps);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}

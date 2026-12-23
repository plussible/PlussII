#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out = load.ts().lag_block({1, 2});
  std::cout << out; std::cout << "\n";
  return 0;
}

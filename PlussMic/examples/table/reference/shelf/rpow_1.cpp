#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto base = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = base.rpow(3.0);
  std::cout << out; std::cout << "\n";
  return 0;
}

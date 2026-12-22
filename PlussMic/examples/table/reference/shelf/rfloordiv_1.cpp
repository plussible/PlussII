#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto out = amounts.rfloordiv(100.0);
  std::cout << out; std::cout << "\n";
  return 0;
}

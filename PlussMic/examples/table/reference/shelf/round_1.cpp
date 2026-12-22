#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({2.4, 2.6, -2.4, -2.6}));
  auto out = values.round();
  std::cout << out; std::cout << "\n";
  return 0;
}

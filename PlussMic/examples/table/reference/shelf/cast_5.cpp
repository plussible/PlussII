#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({1.5, 2.5}));

  auto out = amounts.cast().note();
  std::cout << out; std::cout << "\n";
  return 0;
}

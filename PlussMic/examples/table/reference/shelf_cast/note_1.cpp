#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({1.5, 2.5}));

  std::cout << amounts.cast().note();
  return 0;
}

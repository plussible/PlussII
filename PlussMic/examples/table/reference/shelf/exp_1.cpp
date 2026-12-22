#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({0.0, 1.0, 2.0}));
  auto out = values.exp();
  std::cout << out; std::cout << "\n";
  return 0;
}

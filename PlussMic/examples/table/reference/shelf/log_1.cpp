#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({1.0, 10.0, 100.0}));
  auto out = values.log();
  std::cout << out; std::cout << "\n";
  return 0;
}

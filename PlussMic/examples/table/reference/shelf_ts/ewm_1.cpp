#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = values.ts().ewm(0.5);
  std::cout << out; std::cout << "\n";
  return 0;
}

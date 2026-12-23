#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = values.ts().expanding();
  std::cout << out; std::cout << "\n";
  return 0;
}

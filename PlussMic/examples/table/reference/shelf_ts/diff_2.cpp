#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out2 = load.ts().diff(0);
  std::cout << out2; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out2 = load.ts().lag(-1);
  auto out3 = load.ts().lead(1);
  std::cout << out2; std::cout << "\n";
  std::cout << out3; std::cout << "\n";
  return 0;
}

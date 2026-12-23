#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out_lead = load.ts().returns(-1);
  std::cout << out_lead; std::cout << "\n";
  return 0;
}

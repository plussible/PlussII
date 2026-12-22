#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto pi_ish = Shelf(pluss::make_series({3.14159, 2.71828, -1.23456}));
  auto out2 = pi_ish.round(2);
  std::cout << out2; std::cout << "\n";
  return 0;
}

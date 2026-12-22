#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto edge_cases = Shelf(pluss::make_series({0.0, -5.0}));
  auto out2 = edge_cases.log();
  std::cout << out2; std::cout << "\n";
  return 0;
}

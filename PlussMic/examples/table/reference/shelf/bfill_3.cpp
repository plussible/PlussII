#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto trailing = Shelf(pluss::make_series({
      30.0,
      0.0,
      0.0}), pluss::make_series(std::vector<bool>{true, false, false}));
  auto out3 = trailing.bfill();
  std::cout << out3; std::cout << "\n";
  return 0;
}

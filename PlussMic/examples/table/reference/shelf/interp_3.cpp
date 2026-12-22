#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leading = Shelf(pluss::make_series({
      0.0,
      0.0,
      30.0}), pluss::make_series(std::vector<bool>{false, false, true}));
  auto out3 = leading.interp();
  std::cout << out3; std::cout << "\n";
  return 0;
}

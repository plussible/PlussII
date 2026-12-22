#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_null = Shelf(pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  auto out4 = with_null.shift(1);
  std::cout << out4; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  auto out = numbers.isnull();
  std::cout << out; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));

  auto lagged = load.ts().lag(1);
  std::cout << lagged; std::cout << "\n";
  auto changes = load.ts().diff(1);
  std::cout << changes; std::cout << "\n";
  return 0;
}

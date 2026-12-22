#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"score", Shelf(pluss::make_series({45.0, 88.0, 30.0}))},
      {"bonus", Shelf(pluss::make_series({5.0, 10.0, 2.0}))},
  });
  auto low = orders.features("score") < 50.0;
  auto scoped = orders.mask(low, {"score"});
  std::cout << scoped; std::cout << "\n";
  return 0;
}

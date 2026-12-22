#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = Shelf(values, present);

  auto total = x.nnull() + x.nnan() + x.nposinf() + x.nneginf();
  std::cout << "not ordinary: " << total << " of " << x.size() << "\n";
  std::cout << "ordinary: " << x.size() - total << "\n";
  return 0;
}

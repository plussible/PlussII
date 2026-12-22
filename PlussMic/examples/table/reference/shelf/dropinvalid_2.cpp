#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = Shelf(values, present);

  auto chained = x.dropnull().dropnan().dropinf();
  auto at_once = x.dropinvalid();
  std::cout << "dropnull().dropnan().dropinf()\n";
  std::cout << chained << "\n";
  std::cout << "dropinvalid\n";
  std::cout << at_once << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = Shelf(values, present);

  auto without_missing = x.dropnull();
  auto without_this = x.dropposinf();
  std::cout << "dropnull\n";
  std::cout << without_missing << "\n";
  std::cout << "dropposinf\n";
  std::cout << without_this << "\n";
  return 0;
}

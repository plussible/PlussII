#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto missing = x.isnull();
  auto asked = x.isneginf();
  auto either = x.invalid();
  std::cout << "isnull\n";
  std::cout << missing << "\n";
  std::cout << "isneginf\n";
  std::cout << asked << "\n";
  std::cout << "invalid\n";
  std::cout << either << "\n";
  return 0;
}

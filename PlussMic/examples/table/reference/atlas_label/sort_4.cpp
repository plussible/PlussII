#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_series({2.0, 1.0, 3.0}), pluss::make_series({true, false, true})));
  std::cout << data.label().sort().label().values() << "\n";
  std::cout << data.label().sort(true, false).label().values() << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0}))}}),
  },
      Shelf(pluss::make_series({10.0, 20.0, 30.0})));
  const auto other = Shelf(pluss::make_series({20.0, 40.0}));
  std::cout << data.label().intersect(other) << "\n";
  return 0;
}

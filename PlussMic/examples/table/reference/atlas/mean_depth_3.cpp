#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.mean_depth(false) << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({1.0, 9.0, 9.0, 4.0, 2.0}), pluss::make_series({true, false, false, true, true}))}}),
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).frame(0) << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  pluss::table::WindowOptions options;
  options.closure = pluss::table::WindowClosure::Left;
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Sum, options).frame(0) << "\n";
  return 0;
}

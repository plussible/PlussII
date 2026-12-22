#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  pluss::table::WindowOptions options;
  options.closure = pluss::table::WindowClosure::Left;
  std::cout << data.ts().rolling(2, pluss::table::WindowStatistic::Sum, options) << "\n";
  return 0;
}

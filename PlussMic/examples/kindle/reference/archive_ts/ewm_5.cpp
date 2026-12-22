#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  std::cout << data.ts().ewm(0.5, pluss::table::WindowStatistic::Mean, true, true, 1, true) << "\n";
  return 0;
}

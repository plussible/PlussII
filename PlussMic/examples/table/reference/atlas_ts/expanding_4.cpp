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
  pluss::table::StatisticOptions options;
  options.min_count = 3;
  std::cout << data.ts().expanding(pluss::table::WindowStatistic::Mean, options).frame(0) << "\n";
  return 0;
}

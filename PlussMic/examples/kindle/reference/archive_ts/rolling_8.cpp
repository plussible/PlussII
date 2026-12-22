#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"})))}}),
  });
  std::cout << data.ts().rolling("2D", pluss::table::WindowStatistic::Sum) << "\n";
  return 0;
}

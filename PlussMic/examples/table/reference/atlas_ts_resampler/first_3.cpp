#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 104.0, 108.0, 107.0}))}}, Shelf(pluss::make_timeline({"2024-01-05T00:00:00Z", "2024-01-20T00:00:00Z", "2024-02-03T00:00:00Z", "2024-03-02T00:00:00Z"}))),
  });
  std::cout << data.ts().resample("MS").first().frame(0) << "\n";
  return 0;
}

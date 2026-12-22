#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-05T00:00:00Z"}))),
  });
  std::cout << data.ts().rolling(2).frame(0) << "\n";
  return 0;
}

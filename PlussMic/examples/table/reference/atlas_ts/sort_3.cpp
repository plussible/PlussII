#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({3.0, 1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-03T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  std::cout << data.ts().sort(true, true).frame(0) << "\n";
  return 0;
}

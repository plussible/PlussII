#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
      DataFrame({{"price", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"}))),
  });
  try {
    std::cout << data.ts().resample("D", 0).mean().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "resample: " << e.message() << "\n";
  }
  return 0;
}

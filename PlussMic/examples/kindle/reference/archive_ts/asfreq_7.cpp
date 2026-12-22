#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
      Catalog({{"price", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}), std::nullopt, pluss::table::Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T12:00:00Z", "2024-01-02T00:00:00Z", "2024-01-02T12:00:00Z", "2024-01-04T00:00:00Z", "2024-01-04T12:00:00Z"})))}}),
  });
  try {
    std::cout << data.ts().asfreq("D", 1, pluss::subsp::stats::ts::GapFillMode::Constant) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "asfreq: " << e.message() << "\n";
  }
  return 0;
}

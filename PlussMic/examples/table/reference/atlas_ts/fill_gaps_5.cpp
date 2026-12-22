#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}), pluss::make_series({true, false, true, true}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  try {
    std::cout << data.ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Constant).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}

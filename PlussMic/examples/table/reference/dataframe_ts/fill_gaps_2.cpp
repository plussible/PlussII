#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"reading_id", Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"temp",       Shelf(pluss::make_series({68.0, std::nullopt, std::nullopt, 72.0, std::nullopt}))},
  });
  auto zero = readings.features({"temp"}).ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Zero);
  std::cout << zero; std::cout << "\n";
  return 0;
}

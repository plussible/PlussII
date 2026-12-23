#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"reading_id", Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"temp",       Shelf(pluss::make_series({68.0, std::nullopt, std::nullopt, 72.0, std::nullopt}))},
  });
  std::cout << readings; std::cout << "\n";
  auto forward = readings.features({"temp"}).ts().fill_gaps();
  std::cout << forward; std::cout << "\n";
  auto backward = readings.features({"temp"}).ts().fill_gaps(pluss::subsp::stats::ts::GapFillMode::Backward);
  std::cout << backward; std::cout << "\n";
  return 0;
}

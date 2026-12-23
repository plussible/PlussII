#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto source_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto prices = Shelf(pluss::make_series({100.0, 102.0, 110.0}));
  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto filled = prices.ts().align_to(
      source_axis, grid, TsAlignMode::Exact,
      pluss::subsp::stats::ts::GapFillMode::Constant, -1.0);
  std::cout << filled; std::cout << "\n";
  return 0;
}

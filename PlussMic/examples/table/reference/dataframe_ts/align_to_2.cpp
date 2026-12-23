#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto prices_named = DataFrame(
      {{"price_time", Shelf(pluss::make_timeline({
            "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"}))},
       {"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}});
  std::cout << prices_named; std::cout << "\n";

  auto exact_named = prices_named.ts().align_to("price_time", grid, TsAlignMode::Exact);
  std::cout << exact_named; std::cout << "\n";
  return 0;
}

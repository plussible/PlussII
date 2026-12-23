#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({100.0, 102.0, 110.0}));
  auto grid = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
      "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"}));
  auto short_axis = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));
  try {
    auto bad = prices.ts().align_to(short_axis, grid);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}

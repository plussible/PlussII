#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left_axis = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}));
  auto left = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto right = Shelf(pluss::make_series({100.0, 200.0}));
  auto short_axis = Shelf(pluss::make_timeline({"2024-01-02T00:00:00Z"}));
  try {
    auto bad = left.ts().mul(right, left_axis, short_axis);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // Ticks at 0s, 1s, 2s, 4s, 7s (as whole-second nanosecond ticks).
  auto axis = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1'000'000'000, 2'000'000'000, 4'000'000'000, 7'000'000'000}));
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.ts().timed(axis, 3'000'000'000, TimeWindowStatistic::Mean);
  } catch (const pluss::Error& e) {
    std::cout << "timed: " << e.message() << "\n";
  }
  return 0;
}

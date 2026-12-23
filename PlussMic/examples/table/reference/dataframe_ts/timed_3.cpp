#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"load", Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
          "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"})));

  constexpr std::int64_t two_days = 2LL * 24 * 3600 * 1'000'000'000LL;
  DataFrame bad;
  try {
    auto out = bad.ts().timed(two_days, TimeWindowStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "timed: " << e.message() << "\n";
  }
  return 0;
}

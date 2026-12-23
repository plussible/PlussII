#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  constexpr std::int64_t two_days = 2LL * 24 * 3600 * 1'000'000'000LL;
  auto readings = DataFrame(
      {{"load", Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0, 25.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z",
          "2024-01-04T00:00:00Z", "2024-01-05T00:00:00Z"})));
  auto out_left = readings.ts().timed(
      two_days, TimeWindowStatistic::Sum, StatisticOptions{}, WindowClosure::Left);
  std::cout << out_left; std::cout << "\n";
  return 0;
}

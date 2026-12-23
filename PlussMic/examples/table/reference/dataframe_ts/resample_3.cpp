#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings_named = DataFrame(
      {{"reading_time", Shelf(pluss::make_timeline({
            "2024-01-01T08:00:00Z", "2024-01-01T20:00:00Z",
            "2024-01-03T10:00:00Z", "2024-01-03T15:00:00Z"}))},
       {"value", Shelf(pluss::make_series({10.0, 20.0, 30.0, 5.0}))}});
  std::cout << readings_named; std::cout << "\n";

  auto summed_named = readings_named.ts().resample(
      "reading_time", "D", pluss::subsp::stats::ts::ResampleOp::Sum);
  std::cout << summed_named; std::cout << "\n";
  return 0;
}

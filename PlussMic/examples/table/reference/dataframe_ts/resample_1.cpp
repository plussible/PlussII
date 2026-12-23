#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({10.0, 20.0, 30.0, 5.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T08:00:00Z", "2024-01-01T20:00:00Z",
          "2024-01-03T10:00:00Z", "2024-01-03T15:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto summed = readings.ts().resample("D", pluss::subsp::stats::ts::ResampleOp::Sum);
  std::cout << summed; std::cout << "\n";
  return 0;
}

#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto axis = Shelf(pluss::make_timeline({
      "2024-01-01T08:00:00Z", "2024-01-01T20:00:00Z",
      "2024-01-03T10:00:00Z", "2024-01-03T15:00:00Z"}));
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 5.0}));
  Shelf bad;
  try {
    auto summed = bad.ts().resample(axis, "D", pluss::subsp::stats::ts::ResampleOp::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "resample: " << e.message() << "\n";
  }
  return 0;
}

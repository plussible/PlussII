#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  auto out2 = readings.ts().resample("D").asfreq(0.0);
  std::cout << out2; std::cout << "\n";
  return 0;
}

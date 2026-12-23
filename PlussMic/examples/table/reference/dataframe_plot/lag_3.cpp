#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"level", Shelf(pluss::make_series({10.0, 10.5, 11.0, 10.8, 11.2, 11.5, 11.3, 11.8}))},
  });
  LagPlotOptions oversized;
  oversized.lag = 100;

  auto chart = readings.plot().lag("level", oversized);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}

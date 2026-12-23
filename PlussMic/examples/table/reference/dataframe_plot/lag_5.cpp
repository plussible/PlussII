#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"level", Shelf(pluss::make_series({10.0, 10.5, 11.0, 10.8, 11.2, 11.5, 11.3, 11.8}))},
  });
  LagPlotOptions styled;
  styled.marker_area = 40.0;
  styled.trace_width = 1.5F;

  auto chart = readings.plot().lag("level", styled);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}

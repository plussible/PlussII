#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}));
  DensityPlotOptions options;
  options.points = 200;
  options.alpha = 0.7;
  options.line_width = 2.0;

  auto chart = midterm.plot().density(options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
